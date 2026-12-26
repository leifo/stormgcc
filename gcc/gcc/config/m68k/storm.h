/* Configuration for GNU C-compiler for m68k Amiga with StormC.
   Copyright (C) 1992, 93-99, 2000 Free Software Foundation, Inc.
   Contributed by Markus Poellmann (m.poellmann@haage-partner.com).
   Based on the work of
   Markus M. Wild (wild@amiga.physik.unizh.ch) and
   Kamil Iskra (iskra@student.uci.agh.edu.pl).

This file is part of GNU CC.

GNU CC is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2, or (at your option)
any later version.

GNU CC is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with GNU CC; see the file COPYING.  If not, write to
the Free Software Foundation, 59 Temple Place - Suite 330,
Boston, MA 02111-1307, USA.  */

#include "m68k/m68k.h"
#include "stormsupport.h"


/* Handle some StormC-pragmas for compatibility with StormC */
extern int pragmapriority;
#define HANDLE_PRAGMA(GETC, UNGETC, NAME) 										\
	(((strcmp((NAME), "priority") == 0) 										\
		&&  (((yylex()  ==  CONSTANT)  &&  (TREE_CODE(yylval.ttype) == INTEGER_CST) \
		&&  (pragmapriority = TREE_INT_CST_LOW(yylval.ttype), 1)) 				\
		||  (error("invalid `#pragma priority'"), 0)))							\
	|| ((strcmp((NAME), "libbase") == 0)										\
		&&  ((({int v = yylex(); v == IDENTIFIER || v == TYPENAME;})  &&  (fprintf(asm_out_file, ".stabs \"%s\",33,0,0,0\n", IDENTIFIER_POINTER(yylval.ttype)), 1))	\
		||  (error("invalid `#pragma libbase'"), 0))))


#define TARGET_AMIGAOS
#define STORMCSPECIAL
#define STORMC_REMQUOTES(x) removeQuotationMarks((x))

/* Specs, switches.  */

/* See m68k.h for bits in TARGET_DEFAULT.
   0 means 68000, no hardware fpu (68881/68882/68040/68060).  */

#define TARGET_DEFAULT 0

/* Define __HAVE_68881__ in preprocessor according to the -m flags.
   This will control the use of inline 68881 insns in certain macros.
   Also inform the program which CPU we compile for.
   When creating shared libraries, use different 'errno'.  */


/* amiga/amigaos are the new "standard" defines for the Amiga.
 * MCH_AMIGA, AMIGA, __chip etc. are used in other compilers and are
 * provided for compatibility reasons.  */

#define CPP_PREDEFINES "\
 -Damiga\
 -Damigaos\
 -DMCH_AMIGA\
 -DAMIGA\
 -D__chip=__attribute__((__chip__))\
 -D__saveds=__attribute__((__saveds__))\
 -D__interrupt=__attribute__((__interrupt__))\
 -D__stackext=__attribute__((__stackext__))\
 -D__regargs=__attribute__((__regparm__))\
 -D__stdargs=__attribute__((__stkparm__))\
 -D__aligned=__attribute__((__aligned__(4)))\
 -Asystem(amigaos)\
"


/* Translate '-resident' to '-fbaserel' (they differ in linking stage only).
   Don't put function addresses in registers for PC-relative code.  */

#define CC1_SPEC                            \
  "%{resident:-fbaserel} "                      \
  "%{resident32:-fbaserel32} "                      \
  "%{msmall-code:-fno-function-cse} "

/* Compile with stack extension.  */

#define MASK_STACKEXTEND 0x40000000
#define TARGET_STACKEXTEND (((target_flags & MASK_STACKEXTEND)      \
  && !lookup_attribute ("interrupt",                    \
            TYPE_ATTRIBUTES (TREE_TYPE (current_function_decl)))) \
  || lookup_attribute ("stackext",                  \
               TYPE_ATTRIBUTES (TREE_TYPE (current_function_decl))))

/* Compile with stack checking.  */

#define MASK_STACKCHECK 0x20000000
#define TARGET_STACKCHECK ((target_flags & MASK_STACKCHECK)     \
  && !(target_flags & MASK_STACKEXTEND)                 \
  && !lookup_attribute ("interrupt",                    \
            TYPE_ATTRIBUTES (TREE_TYPE (current_function_decl))) \
  && !lookup_attribute ("stackext",                 \
            TYPE_ATTRIBUTES (TREE_TYPE (current_function_decl))))

/* Compile with a4 restoring in public functions.  */

#define MASK_RESTORE_A4 0x10000000
#define TARGET_RESTORE_A4                       \
  ((target_flags & MASK_RESTORE_A4) && TREE_PUBLIC (current_function_decl))

/* Compile with a4 restoring in all functions.  */

#define MASK_ALWAYS_RESTORE_A4 0x08000000
#define TARGET_ALWAYS_RESTORE_A4 (target_flags & MASK_ALWAYS_RESTORE_A4)

/* When doing small data, we could use A6 as baseregister alternatively. */

#define MASK_USE_A6 0x04000000
#define TARGET_USE_A6 (target_flags & MASK_USE_A6)

/* Provide a dummy entry for the '-msmall-code' switch.  This is used by
   the assembler and '*_SPEC'.  */

#undef SUBTARGET_SWITCHES
#define SUBTARGET_SWITCHES                      \
    { "small-code", 0},                         \
    { "stackcheck", MASK_STACKCHECK},                   \
    { "no-stackcheck", - MASK_STACKCHECK},              \
    { "stackextend", MASK_STACKEXTEND},                 \
    { "no-stackextend", - MASK_STACKEXTEND},                \
    { "fixedstack", - (MASK_STACKCHECK|MASK_STACKEXTEND)},      \
    { "restore-a4", MASK_RESTORE_A4},                   \
    { "no-restore-a4", - MASK_RESTORE_A4},              \
    { "always-restore-a4", MASK_ALWAYS_RESTORE_A4},         \
    { "no-always-restore-a4", - MASK_ALWAYS_RESTORE_A4},\
	{ "use-a6", MASK_USE_A6},

#undef SUBTARGET_OVERRIDE_OPTIONS
#define SUBTARGET_OVERRIDE_OPTIONS                  \
do                                  \
  {                                 \
    if (!TARGET_68020 && flag_pic==4)                   \
      error ("-fbaserel32 is not supported on the 68000 or 68010\n");   \
  }                                 \
while (0)

/* Various ABI issues.  */

/* This is (almost;-) BSD, so it wants DBX format.  */

#define DBX_DEBUGGING_INFO

/* GDB goes mad if it sees the function end marker.  */

#define NO_DBX_FUNCTION_END 1

/* Allow folding division by zero.  */

#define REAL_INFINITY

/* Don't try using XFmode since we don't have appropriate runtime software
   support.  */
#undef LONG_DOUBLE_TYPE_SIZE
#define LONG_DOUBLE_TYPE_SIZE 64

/* Use A5 as framepointer instead of A6, since the AmigaOS ABI requires A6
   to be used as a shared library base pointer in direct library calls.  */

#undef FRAME_POINTER_REGNUM
#define FRAME_POINTER_REGNUM 13
#undef ARG_POINTER_REGNUM
#define ARG_POINTER_REGNUM 13

/* We use A4 for the PIC pointer, not A5, which is the framepointer.  */

#undef PIC_OFFSET_TABLE_REGNUM
#define PIC_OFFSET_TABLE_REGNUM (TARGET_USE_A6 ? 14 : 12)

/* The AmigaOS ABI does not define how structures should be returned, so,
   contrary to 'm68k.h', we prefer a multithread-safe solution.  */

#undef PCC_STATIC_STRUCT_RETURN

/* Setup a default shell return value for those (gazillion..) programs that
   (inspite of ANSI-C) declare main() to be void (or even VOID...) and thus
   cause the shell to randomly caugh upon executing such programs (contrary
   to Unix, AmigaOS scripts are terminated with an error if a program returns
   with an error code above the `error' or even `failure' level
   (which is configurable with the FAILAT command)).  */

#define DEFAULT_MAIN_RETURN c_expand_return (integer_zero_node)

#undef WCHAR_TYPE
#define WCHAR_TYPE "unsigned int"

/* Support sections in chip memory, currently '.datachip' only.  */
#define ASM_OUTPUT_SECTION_NAME(FILE, DECL, NAME, RELOC)        \
  fprintf ((FILE), "\t%s\n", (NAME))

/* We define ASM_OUTPUT_SECTON_NAME, but we don't support arbitrary sections,
   including '.gcc_except_table', so we emulate the standard behaviour.  */
#define EXCEPTION_SECTION()                     \
do                                  \
  {                                 \
    if (flag_pic)                           \
      data_section ();                          \
    else                                \
      readonly_data_section ();                     \
  }                                 \
while(0)

#define EH_FRAME_SECTION() readonly_data_section ()

/* Use sjlj exceptions until problems with DWARF2 unwind info on a.out
   targets using GNU ld are fixed.  */
#define DWARF2_UNWIND_INFO  0

/* GAS supports alignment up to 32768 bytes.  */
#undef ASM_OUTPUT_ALIGN
#define ASM_OUTPUT_ALIGN(FILE, LOG)                 \
do                                  \
  {                                 \
    if ((LOG) == 1)                         \
      fprintf ((FILE), "\t.even\n");                    \
    else                                \
      fprintf ((FILE), "\t.align %d\n", (LOG));             \
  }                                 \
while (0)

#define MAX_OFILE_ALIGNMENT ((1 << 15)*BITS_PER_UNIT)

/* It is not uncommon to use a custom startup code on AmigaOS.  The OS
   starts an application by jumping to the first byte of the text section,
   so we prefer the constants to be put after the functions.  */
/* FIXME: Disabled for now, it's buggy.  */

/* #define CONSTANT_AFTER_FUNCTION_P(EXP) 1 */ /**/

/* Call __flush_cache() after building the trampoline: it will call
   an appropriate OS cache-clearing routine.  */

#undef FINALIZE_TRAMPOLINE
#define FINALIZE_TRAMPOLINE(TRAMP)                  \
  emit_library_call (gen_rtx (SYMBOL_REF, Pmode, "__flush_cache"),  \
             0, VOIDmode, 2, (TRAMP), Pmode,            \
             GEN_INT (TRAMPOLINE_SIZE), SImode)

/* Baserel support.  */

/* Given that symbolic_operand(X), return TRUE if no special
   base relative relocation is necessary */

#define LEGITIMATE_BASEREL_OPERAND_P(X)                 \
  (flag_pic >= 3 && read_only_operand (X))

#undef LEGITIMATE_PIC_OPERAND_P
#define LEGITIMATE_PIC_OPERAND_P(X)                 \
  (! symbolic_operand (X, VOIDmode) || LEGITIMATE_BASEREL_OPERAND_P (X))

/* Define this macro if references to a symbol must be treated
   differently depending on something about the variable or
   function named by the symbol (such as what section it is in).

   The macro definition, if any, is executed immediately after the
   rtl for DECL or other node is created.
   The value of the rtl will be a `mem' whose address is a
   `symbol_ref'.

   The usual thing for this macro to do is to a flag in the
   `symbol_ref' (such as `SYMBOL_REF_FLAG') or to store a modified
   name string in the `symbol_ref' (if one bit is not enough
   information).

   On the Amiga we use this to indicate if references to a symbol should be
   absolute or base relative.  */

#define ENCODE_SECTION_INFO(DECL)                   \
do                                  \
  {                                 \
    if (TREE_CODE (DECL) == FUNCTION_DECL)              \
      SYMBOL_REF_FLAG (XEXP (DECL_RTL (DECL), 0)) = 1;          \
    else                                \
      {                                 \
    rtx rtl = (TREE_CODE_CLASS (TREE_CODE (DECL)) != 'd'        \
           ? TREE_CST_RTL (DECL) : DECL_RTL (DECL));        \
    if ((RTX_UNCHANGING_P (rtl) && !MEM_VOLATILE_P (rtl)        \
         && (flag_pic<3 || (TREE_CODE (DECL) == STRING_CST      \
                && !flag_writable_strings)      \
         || amigaos_put_in_text (DECL)))            \
        || (TREE_CODE (DECL) == VAR_DECL                \
        && DECL_SECTION_NAME (DECL) != NULL_TREE))      \
      SYMBOL_REF_FLAG (XEXP (rtl, 0)) = 1;              \
      }                                 \
  }                                 \
while (0)

#define LIBCALL_ENCODE_SECTION_INFO(FUN)                \
do                                  \
  {                                 \
    if (flag_pic >= 3)                          \
      SYMBOL_REF_FLAG (FUN) = 1;                    \
  }                                 \
while (0)

/* according to varasm.c, RELOC referrs *only* to whether constants (!)
   are addressed by address. */

#undef SELECT_SECTION
#define SELECT_SECTION(DECL, RELOC)                 \
{                                   \
  if (TREE_CODE (DECL) == STRING_CST)                   \
    {                                   \
      if (! flag_writable_strings)                  \
    readonly_data_section ();                   \
      else                              \
    data_section ();                        \
    }                                   \
  else if (TREE_CODE (DECL) == VAR_DECL)                \
    {                                   \
      if (TREE_READONLY (DECL)                      \
      && ! TREE_THIS_VOLATILE (DECL)                \
      && DECL_INITIAL (DECL)                    \
      && (DECL_INITIAL (DECL) == error_mark_node            \
          || TREE_CONSTANT (DECL_INITIAL (DECL)))           \
      && (!flag_pic || (flag_pic<3 && !RELOC)           \
          || SYMBOL_REF_FLAG (XEXP (DECL_RTL (DECL), 0))))      \
    readonly_data_section ();                   \
      else                              \
    data_section ();                        \
    }                                   \
  else if ((!flag_pic || (flag_pic<3 && !RELOC))            \
       && SYMBOL_REF_FLAG (XEXP ((TREE_CODE_CLASS (TREE_CODE (DECL))\
        != 'd' ? TREE_CST_RTL (DECL) : DECL_RTL (DECL)), 0)))   \
    readonly_data_section ();                       \
  else                                  \
    data_section ();                            \
}

/* Reserve PIC_OFFSET_TABLE_REGNUM (A4) for doing PIC relocation if position
   independent code is being generated, by making it a fixed register. */

/*#define CONDITIONAL_REGISTER_USAGE                  \
do                                  \
  {                                 \
    // Prevent saving/restoring of the base reg.              \
    if (flag_pic >= 3)                          \
      {                                 \
    call_used_regs[PIC_OFFSET_TABLE_REGNUM] = 1;            \
    fixed_regs[PIC_OFFSET_TABLE_REGNUM] = 1;            \
      }                                 \
  }                                 \
while (0)*/

/* Preserve the initial value of a4.  */

#define PROLOGUE_EXTRA_SAVE(MASK, NUM_SAVED_REGS)           \
do                                  \
  {                                 \
    if (amigaos_restore_a4 ())                      \
      {                                 \
    (MASK) |= 1 << (15 - PIC_OFFSET_TABLE_REGNUM);          \
    (NUM_SAVED_REGS)++;                     \
      }                                 \
  }                                 \
while (0)

/* Restore the initial value of a4.  */

#define EPILOGUE_EXTRA_RESTORE(MASK, NREGS)             \
do                                  \
  {                                 \
    if (amigaos_restore_a4 ())                      \
      {                                 \
    (MASK) |= 1 << PIC_OFFSET_TABLE_REGNUM;             \
    (NREGS)++;                          \
      }                                 \
  }                                 \
while (0)

#define HAVE_ALTERNATE_PIC_SETUP (flag_pic >= 3)

/* Make a4 point at data hunk.  */

void amigaos_alternate_pic_setup ();
#define ALTERNATE_PIC_SETUP(STREAM)                 \
  (amigaos_alternate_pic_setup (STREAM))

/* If preserving a4, let the code generator know about it.  */

#undef SUBTARGET_INITIAL_FP_OFFSET
#define SUBTARGET_INITIAL_FP_OFFSET(OFFSET)             \
do                                  \
  {                                 \
    if (amigaos_restore_a4 ())                      \
      (OFFSET) += 4;                            \
  }                                 \
while (0)

/* Determine if the epilogue should be output as RTL.
   Don't do it if preserving a4.  */

#undef USE_RETURN_INSN
#define USE_RETURN_INSN (use_return_insn () && ! amigaos_restore_a4 ())

/* Attribute support.  */

/* A C expression whose value is nonzero if IDENTIFIER with arguments
   ARGS is a valid machine specific attribute for DECL.  The attributes
   in ATTRIBUTES have previously been assigned to DECL.  */

#define VALID_MACHINE_DECL_ATTRIBUTE(DECL, ATTRIBUTES, IDENTIFIER, ARGS) \
  (valid_amigaos_decl_attribute ((DECL), (IDENTIFIER)))

/* A C expression whose value is nonzero if IDENTIFIER with arguments
   ARGS is a valid machine specific attribute for TYPE.  The attributes
   in ATTRIBUTES have previously been assigned to TYPE.  */

#undef VALID_MACHINE_TYPE_ATTRIBUTE
#define VALID_MACHINE_TYPE_ATTRIBUTE(TYPE, ATTRIBUTES, IDENTIFIER, ARGS) \
  (valid_amigaos_type_attribute ((TYPE), (ATTRIBUTES), (IDENTIFIER), (ARGS)))

/* Generate the test of d0 before return to set cc register in 'interrupt'
   function.  */

#define EPILOGUE_END_HOOK(STREAM)                   \
do                                  \
  {                                 \
    if (lookup_attribute ("interrupt",                  \
              TYPE_ATTRIBUTES (TREE_TYPE (current_function_decl)))) \
      asm_fprintf ((STREAM), "\ttstl %Rd0\n");              \
  }                                 \
while (0)

/* begin-GG-local: explicit register specification for parameters */

/* Note: this is an extension of m68k_args */
struct amigaos_args
{
  int num_of_regs;
  long regs_already_used;
  int last_arg_reg;
  int last_arg_len;
  void *formal_type; /* New field: formal type of the current argument.  */
};

/* A C type for declaring a variable that is used as the first
   argument of `FUNCTION_ARG' and other related values.  */

#undef CUMULATIVE_ARGS
#define CUMULATIVE_ARGS struct amigaos_args

/* Max. number of data, address and float registers to be used for passing
   integer, pointer and float arguments when TARGET_REGPARM.
   It's 4, so d0-d3, a0-a3 and fp0-fp3 can be used.  */

#define M68K_MAX_REGPARM 4

/* The default number of data, address and float registers to use when
   user specified '-mregparm' switch, not '-mregparm=<value>' option.  */

#define M68K_DEFAULT_REGPARM 2

/* Initialize a variable CUM of type CUMULATIVE_ARGS
   for a call to a function whose data type is FNTYPE.
   For a library call, FNTYPE is 0. */

#undef INIT_CUMULATIVE_ARGS
#define INIT_CUMULATIVE_ARGS(CUM,FNTYPE,LIBNAME,INDIRECT)       \
  (amigaos_init_cumulative_args(&(CUM), (FNTYPE)))

/* Update the data in CUM to advance over an argument
   of mode MODE and data type TYPE.
   (TYPE is null for libcalls where that information may not be available.)  */

#undef FUNCTION_ARG_ADVANCE
#define FUNCTION_ARG_ADVANCE(CUM, MODE, TYPE, NAMED)            \
  (amigaos_function_arg_advance (&(CUM)))

/* A C expression that controls whether a function argument is passed
   in a register, and which register. */

#undef FUNCTION_ARG
#define FUNCTION_ARG(CUM, MODE, TYPE, NAMED) \
  ((struct rtx_def *)amigaos_function_arg (&(CUM), (MODE), (TYPE)))

/* For an arg passed partly in registers and partly in memory,
   this is the number of registers used.
   For args passed entirely in registers or entirely in memory, zero.  */

#undef FUNCTION_ARG_PARTIAL_NREGS
#define FUNCTION_ARG_PARTIAL_NREGS(CUM, MODE, TYPE, NAMED) 0

/* A C expression whose value is zero if the attributes on TYPE1 and
   TYPE2 are incompatible, one if they are compatible, and two if they
   are nearly compatible (which causes a warning to be generated).  */

#undef COMP_TYPE_ATTRIBUTES
#define COMP_TYPE_ATTRIBUTES(TYPE1, TYPE2)              \
  (comp_amigaos_type_attributes ((TYPE1), (TYPE2)))

/* end-GG-local */

/* Stack checking and automatic extension support.  */

void amigaos_prologue_begin_hook ();
#define PROLOGUE_BEGIN_HOOK(STREAM, FSIZE)              \
  (amigaos_prologue_begin_hook ((STREAM), (FSIZE)))

#define HAVE_ALTERNATE_FRAME_SETUP_F(FSIZE) TARGET_STACKEXTEND

void amigaos_alternate_frame_setup_f ();
#define ALTERNATE_FRAME_SETUP_F(STREAM, FSIZE)              \
  (amigaos_alternate_frame_setup_f ((STREAM), (FSIZE)))

#define HAVE_ALTERNATE_FRAME_SETUP(FSIZE) TARGET_STACKEXTEND

void amigaos_alternate_frame_setup ();
#define ALTERNATE_FRAME_SETUP(STREAM, FSIZE)                \
  (amigaos_alternate_frame_setup ((STREAM), (FSIZE)))

#define HAVE_ALTERNATE_FRAME_DESTR_F(FSIZE)             \
  (TARGET_STACKEXTEND && current_function_calls_alloca)

#define ALTERNATE_FRAME_DESTR_F(STREAM, FSIZE)              \
  (asm_fprintf ((STREAM), "\tjra %U__unlk_a5_rts\n"))

#define HAVE_ALTERNATE_RETURN                       \
  (TARGET_STACKEXTEND && frame_pointer_needed &&            \
   current_function_calls_alloca)

#define ALTERNATE_RETURN(STREAM)

struct rtx_def* gen_stack_cleanup_call ();
#define HAVE_restore_stack_nonlocal TARGET_STACKEXTEND
#define gen_restore_stack_nonlocal gen_stack_cleanup_call

#define HAVE_restore_stack_function TARGET_STACKEXTEND
#define gen_restore_stack_function gen_stack_cleanup_call

#define HAVE_restore_stack_block TARGET_STACKEXTEND
#define gen_restore_stack_block gen_stack_cleanup_call

#undef TARGET_ALTERNATE_ALLOCATE_STACK
#define TARGET_ALTERNATE_ALLOCATE_STACK 1

#define ALTERNATE_ALLOCATE_STACK(OPERANDS)              \
do                                  \
  {                                 \
    amigaos_alternate_allocate_stack (OPERANDS);            \
    DONE;                               \
  }                                 \
while (0)

/* begin-GG-local: dynamic libraries */

/* This macro is used to check if all collect2 facilities should be used.
   We need a few special ones, like stripping after linking.  */

#define DO_COLLECTING (do_collecting || amigaos_do_collecting())

/* This macro is called in collect2 for every GCC argument name.
   ARG is a part of commandline (without '\0' at the end).  */

#define COLLECT2_GCC_OPTIONS_HOOK(ARG) amigaos_gccopts_hook(ARG)

/* This macro is called in collect2 for every ld's "-l" or "*.o" or "*.a"
   argument.  ARG is a complete argument, with '\0' at the end.  */

#define COLLECT2_LIBNAME_HOOK(ARG) amigaos_libname_hook(ARG)

/* This macro is called at collect2 exit, to clean everything up.  */

#define COLLECT2_EXTRA_CLEANUP amigaos_collect2_cleanup

/* This macro is called just before the first linker invocation.
   LD1_ARGV is "char** argv", which will be passed to "ld".  STRIP is an
   *address* of "strip_flag" variable.  */

#define COLLECT2_PRELINK_HOOK(LD1_ARGV, STRIP) \
amigaos_prelink_hook((LD1_ARGV), (STRIP))

/* This macro is called just after the first linker invocation, in place of
   "nm" and "ldd".  OUTPUT_FILE is the executable's filename.  */

#define COLLECT2_POSTLINK_HOOK(OUTPUT_FILE) amigaos_postlink_hook(OUTPUT_FILE)

/* If defined, a C expression whose value is a string containing the
   assembler operation to identify the following data as uninitialized global
   data.  */
#define BSS_SECTION_ASM_OP "\t.bss"

/* A C statement (sans semicolon) to output to the stdio stream
   FILE the assembler definition of uninitialized global DECL named
   NAME whose size is SIZE bytes.  The variable ROUNDED
   is the size rounded up to whatever alignment the caller wants.
   Try to use asm_output_bss to implement this macro.  */
#define ASM_OUTPUT_BSS(FILE, DECL, NAME, SIZE, ROUNDED) \
  asm_output_bss ((FILE), (DECL), (NAME), (SIZE), (ROUNDED))


/* We don't need CTOR's and DTOR's lists */
#define ASM_OUTPUT_DESTRUCTOR(x, y)
#define ASM_OUTPUT_CONTRUCTOR(x, y)


/* We don't have to inform GDB about compiler or language. */
#define ASM_IDENTIFY_GCC(x)
#define ASM_IDENTIFY_LANGUAGE(x)


/* end-GG-local */

