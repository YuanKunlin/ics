#include <proc.h>
#include <elf.h>

#ifdef __LP64__
# define Elf_Ehdr Elf64_Ehdr
# define Elf_Phdr Elf64_Phdr
#else
# define Elf_Ehdr Elf32_Ehdr
# define Elf_Phdr Elf32_Phdr
#endif

static uintptr_t loader(PCB *pcb, const char *filename) {
  // /* read ELF head */
  // Elf_Ehdr ehdr;
  // ramdisk_read(&ehdr, 0, sizeof(Elf_Ehdr));
  // Elf_Phdr phdrs[ehdr.e_phnum];
  // ramdisk_read(phdrs, ehdr.e_ehsize, sizeof(Elf_Phdr)*ehdr.e_phnum);
  // for (size_t i = 0; i < ehdr.e_phnum; ++i) {
  //   if (phdrs[i].p_type == PT_LOAD) {
  //     // 从 ramdisk 中偏移位置 phdrs[i].p_offset 开始读取一段长度为 phdrs[i].p_memsz 的数据，写入到内存地址 phdrs[i].p_vaddr
  //     // 清空内存中从 phdrs[i].p_vaddr+phdrs[i].p_filesz 到 phdrs[i].p_vaddr+phdrs[i].p_memsz 的内容
  //   }
  // }
  // return ehdr.e_entry;
  return 0;
}

void naive_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);
  Log("Jump to entry = %p", entry);
  ((void(*)())entry) ();
}

