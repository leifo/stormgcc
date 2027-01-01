/* WarpOS on classic Amiga PowerPC.  Included after rs6000/sysv4.h.
   This file is part of GCC and is licensed under GPL-3.0-or-later.  */
#undef TARGET_WARPOS
#define TARGET_WARPOS 1

/* PowerOpen argument slots and register save area, with raw code pointers.  */
#undef RS6000_ABI_NAME
#define RS6000_ABI_NAME "aixdesc"
#undef DOT_SYMBOLS
#define DOT_SYMBOLS 0
#undef USER_LABEL_PREFIX
#define USER_LABEL_PREFIX "_"
#undef TOC_SECTION_ASM_OP
#define TOC_SECTION_ASM_OP "\t.section\t\".tocd\",\"aw\""
#undef ABI_STACK_BOUNDARY
#define ABI_STACK_BOUNDARY 64
#undef PREFERRED_STACK_BOUNDARY
#define PREFERRED_STACK_BOUNDARY 64

/* The prototype only supports a shared r2 base and the 32-bit hard-float
   PowerOpen convention.  Refuse options that would quietly change it.  */
#define SUB3TARGET_OVERRIDE_OPTIONS                                      \
  do                                                                    \
    {                                                                   \
      if (DEFAULT_ABI != ABI_AIX || TARGET_LITTLE_ENDIAN                \
          || !TARGET_HARD_FLOAT || TARGET_ALTIVEC || TARGET_POWERPC64   \
          || TARGET_MINIMAL_TOC || flag_pic)                            \
        error ("unsupported ABI options for the WarpOS prototype");      \
    }                                                                   \
  while (0)

/* The stock cross linker cannot produce a WarpOS EHF executable.  */
#undef LINK_SPEC
#define LINK_SPEC "%eUse -c and link the WarpOS objects with vlink"

/* Match StormGCC's SImode rule, including arrays.  A global pack(2)
   would also reduce the alignment of floating-point fields.  */
#undef ADJUST_FIELD_ALIGN
#define ADJUST_FIELD_ALIGN(FIELD, TYPE, COMPUTED) \
  (TYPE_MODE (strip_array_types (TYPE)) == SImode \
   ? MIN ((COMPUTED), 16) : (COMPUTED))

#undef TARGET_OS_CPP_BUILTINS
#define TARGET_OS_CPP_BUILTINS()                \
  do                                            \
    {                                           \
      builtin_define ("__PPC__");               \
      builtin_define_std ("amiga");             \
      builtin_define_std ("amigaos");           \
      builtin_define ("MCH_AMIGA");             \
      builtin_define ("__WARPOS__");            \
      builtin_define ("AMIGA");                 \
      builtin_assert ("system=amigaos");        \
      builtin_assert ("cpu=powerpc");           \
      builtin_assert ("machine=powerpc");       \
    }                                           \
  while (0)
