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
  /* read ELF head */
  Elf_Ehdr ehdr;
  ramdisk_read(&ehdr, 0, sizeof(Elf_Ehdr));
  //验证魔数
  assert(ehdr.e_ident[EI_MAG0] == ELFMAG0 &&
         ehdr.e_ident[EI_MAG1] == ELFMAG1 &&
         ehdr.e_ident[EI_MAG2] == ELFMAG2 &&
         ehdr.e_ident[EI_MAG3] == ELFMAG3);

  Elf_Phdr phdrs[ehdr.e_phnum];
  ramdisk_read(phdrs, ehdr.e_phoff, sizeof(Elf_Phdr)*ehdr.e_phnum);
  for (size_t i = 0; i < ehdr.e_phnum; ++i) {
    if (phdrs[i].p_type == PT_LOAD) {
      if (phdrs[i].p_filesz > 0) {
        ramdisk_read((void*)phdrs[i].p_vaddr,phdrs[i].p_offset, phdrs[i].p_filesz);
      }
      if (phdrs[i].p_memsz > phdrs[i].p_filesz) {
        uintptr_t bss_start = phdrs[i].p_vaddr + phdrs[i].p_filesz;
        size_t bss_size = phdrs[i].p_memsz - phdrs[i].p_filesz;
        memset((void*)bss_start, 0, bss_size);
      }
    }
  }
  return ehdr.e_entry;
}

void naive_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);
  Log("Jump to entry = %p", entry);
  ((void(*)())entry) ();
  printf("naive_uload should not return\n");
  assert(0);
}

