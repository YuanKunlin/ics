#include <utils/elf.h>
#include <common.h>
#include <stdio.h>
#include <string.h>

#ifdef CONFIG_FTRACE

typedef struct {
    uint32_t st_name;
    uint32_t st_value;
    uint32_t st_size;
    uint8_t  st_info;
    uint8_t  st_other;
    uint16_t st_shndx;
} Elf32_Sym;

static Elf32_Sym *symtab = NULL;
static char *strtab = NULL;
static uint32_t symtab_count = 0;
static uint32_t strtab_size = 0;

// 安全的文件读取函数
static bool safe_fread(void *ptr, size_t size, size_t count, FILE *file) {
    return fread(ptr, size, count, file) == count;
}

// 读取 ELF 文件
static bool read_elf_file(const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        printf("Failed to open ELF file: %s\n", filename);
        return false;
    }

    // 读取 ELF 头
    Elf32_Ehdr ehdr;
    if (!safe_fread(&ehdr, sizeof(ehdr), 1, file)) {
        fclose(file);
        return false;
    }

    // 检查 ELF 魔数
    if (ehdr.e_ident[0] != 0x7f || ehdr.e_ident[1] != 'E' || 
        ehdr.e_ident[2] != 'L' || ehdr.e_ident[3] != 'F') {
        fclose(file);
        return false;
    }

    // 查找符号表和字符串表
    Elf32_Shdr shdr;
    char *shstrtab = NULL;
    
    // 读取节头字符串表
    if (fseek(file, ehdr.e_shoff + ehdr.e_shstrndx * ehdr.e_shentsize, SEEK_SET) != 0) {
        fclose(file);
        return false;
    }
    if (!safe_fread(&shdr, sizeof(shdr), 1, file)) {
        fclose(file);
        return false;
    }
    
    shstrtab = malloc(shdr.sh_size);
    if (!shstrtab) {
        fclose(file);
        return false;
    }
    
    if (fseek(file, shdr.sh_offset, SEEK_SET) != 0) {
        free(shstrtab);
        fclose(file);
        return false;
    }
    if (!safe_fread(shstrtab, shdr.sh_size, 1, file)) {
        free(shstrtab);
        fclose(file);
        return false;
    }

    // 遍历所有节头
    for (int i = 0; i < ehdr.e_shnum; i++) {
        if (fseek(file, ehdr.e_shoff + i * ehdr.e_shentsize, SEEK_SET) != 0) {
            free(shstrtab);
            fclose(file);
            return false;
        }
        if (!safe_fread(&shdr, sizeof(shdr), 1, file)) {
            free(shstrtab);
            fclose(file);
            return false;
        }

        char *name = shstrtab + shdr.sh_name;

        if (shdr.sh_type == SHT_SYMTAB && strcmp(name, ".symtab") == 0) {
            // 找到符号表
            symtab_count = shdr.sh_size / sizeof(Elf32_Sym);
            symtab = malloc(shdr.sh_size);
            if (!symtab) {
                free(shstrtab);
                fclose(file);
                return false;
            }
            if (fseek(file, shdr.sh_offset, SEEK_SET) != 0) {
                free(symtab);
                free(shstrtab);
                fclose(file);
                return false;
            }
            if (!safe_fread(symtab, shdr.sh_size, 1, file)) {
                free(symtab);
                free(shstrtab);
                fclose(file);
                return false;
            }
        }
        else if (shdr.sh_type == SHT_STRTAB && strcmp(name, ".strtab") == 0) {
            // 找到字符串表
            strtab_size = shdr.sh_size;
            strtab = malloc(strtab_size);
            if (!strtab) {
                free(shstrtab);
                fclose(file);
                return false;
            }
            if (fseek(file, shdr.sh_offset, SEEK_SET) != 0) {
                free(strtab);
                free(shstrtab);
                fclose(file);
                return false;
            }
            if (!safe_fread(strtab, strtab_size, 1, file)) {
                free(strtab);
                free(shstrtab);
                fclose(file);
                return false;
            }
        }
    }

    free(shstrtab);
    fclose(file);
    return (symtab != NULL && strtab != NULL);
}

// 根据地址查找函数名
const char *find_function_name(vaddr_t addr) {
    if (!symtab || !strtab) return NULL;

    for (uint32_t i = 0; i < symtab_count; i++) {
        Elf32_Sym *sym = &symtab[i];
        // 检查是否是函数 (STT_FUNC) 并且在指定地址
        uint8_t type = ELF32_ST_TYPE(sym->st_info);
        if (type == STT_FUNC && addr >= sym->st_value && addr < sym->st_value + sym->st_size) {
            return strtab + sym->st_name;
        }
    }
    return NULL;
}

// 初始化 ftrace
bool init_ftrace(const char *elf_filename) {
    if (!elf_filename) return false;
    return read_elf_file(elf_filename);
}

// 清理资源
void cleanup_ftrace() {
    if (symtab) free(symtab);
    if (strtab) free(strtab);
    symtab = NULL;
    strtab = NULL;
    symtab_count = 0;
    strtab_size = 0;
}

#endif