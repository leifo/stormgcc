/* Configuration for GNU C-compiler for m68k Amiga, running AmigaOS.
   Copyright (C) 1992, 93-96, 1997 Free Software Foundation, Inc.
   Contributed by Markus M. Wild (wild@amiga.physik.unizh.ch).
   Heavily modified by Kamil Iskra (iskra@student.uci.agh.edu.pl).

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

#include "config.h"
#include "system.h"
#include "rtl.h"
#include "output.h"
#include "tree.h"
#include "flags.h"
#include "expr.h"


/* Specify number of registers for integer, pointer and float arguments.  */
int m68k_regparm;


/* Baserel support.  */

/* Does operand (which is a symbolic_operand) live in text space? If
   so SYMBOL_REF_FLAG, which is set by ENCODE_SECTION_INFO, will be true.

   This function is used in base relative code generation. */

int
read_only_operand (operand)
     rtx operand;
{
  if (GET_CODE (operand) == CONST)
    operand = XEXP (XEXP (operand, 0), 0);
  if (GET_CODE (operand) == SYMBOL_REF)
    return SYMBOL_REF_FLAG (operand) || CONSTANT_POOL_ADDRESS_P (operand);
  return 1;
}

/* This function is used while generating a base relative code.
   It returns 1 if a decl is not relocatable, i. e., if it can be put
   in the text section.
   Currently, it's very primitive: it just checks if the object size
   is less than 4 bytes (i. e., if it can hold a pointer).  It also
   supports arrays and floating point types.  */

int
amigaos_put_in_text (decl)
     tree decl;
{
  tree type = TREE_TYPE (decl);
  if (TREE_CODE (type) == ARRAY_TYPE)
    type = TREE_TYPE (type);
  return (TREE_INT_CST_HIGH (TYPE_SIZE (type)) == 0
      && TREE_INT_CST_LOW (TYPE_SIZE (type)) < 32)
     || FLOAT_TYPE_P (type);
}

/* Common routine used to check if a4 should be preserved/restored.  */

int
amigaos_restore_a4 ()
{
  return (flag_pic >= 3 &&
      (TARGET_RESTORE_A4 || TARGET_ALWAYS_RESTORE_A4
       || lookup_attribute ("saveds",
                TYPE_ATTRIBUTES (TREE_TYPE (current_function_decl)))));
}

void
amigaos_alternate_pic_setup (stream)
     FILE *stream;
{
  if (TARGET_RESTORE_A4 || TARGET_ALWAYS_RESTORE_A4)
    asm_fprintf (stream, TARGET_USE_A6 ? "\tjbsr %U__restore_a6\n" : "\tjbsr %U__restore_a4\n");
  else if (lookup_attribute ("saveds",
                 TYPE_ATTRIBUTES (TREE_TYPE (current_function_decl))))
    asm_fprintf (stream, TARGET_USE_A6 ? "\tlea %ULinkerDB,%Ra6\n" : "\tlea %ULinkerDB,%Ra4\n");
}

/* Attributes support.  */

#define AMIGA_CHIP_SECTION_NAME ".datachip"

/* Return nonzero if IDENTIFIER with arguments ARGS is a valid machine
   specific attribute for DECL.  The attributes in ATTRIBUTES have previously
   been assigned to DECL. */

int
valid_amigaos_decl_attribute (decl, identifier)
     tree decl, identifier;
{
  if (TREE_CODE (decl) == VAR_DECL)
    if (is_attribute_p ("chip", identifier))
#ifdef ASM_OUTPUT_SECTION_NAME
      {
    if (! TREE_STATIC (decl) && ! DECL_EXTERNAL (decl))
      error ("`chip' attribute cannot be specified for local variables");
    else
      {
        /* The decl may have already been given a section attribute from
           a previous declaration.  Ensure they match.  */
        if (DECL_SECTION_NAME (decl) == NULL_TREE)
          DECL_SECTION_NAME (decl) =
        build_string (strlen (AMIGA_CHIP_SECTION_NAME) + 1,
                  AMIGA_CHIP_SECTION_NAME);
        else if (strcmp (TREE_STRING_POINTER (DECL_SECTION_NAME (decl)),
                 AMIGA_CHIP_SECTION_NAME) != 0)
          {
        error_with_decl (decl,
            "`chip' for `%s' conflicts with previous declaration");
        return 0;
          }
        return 1;
      }
      }
#else
      error ("`chip' attribute is not supported for this target");
#endif

  return 0;
}

/* Return nonzero if IDENTIFIER with arguments ARGS is a valid machine
   specific attribute for TYPE.  The attributes in ATTRIBUTES have previously
   been assigned to TYPE.  */

int
valid_amigaos_type_attribute (type, attributes, identifier, args)
     tree type, attributes, identifier, args;
{
	if (TREE_CODE (type) == FUNCTION_TYPE || TREE_CODE (type) == METHOD_TYPE)
	{
		/* 'regparm' accepts one optional argument - number of registers in
		single class that should be used to pass arguments.  */
		if (is_attribute_p ("regparm", identifier))
		{
			if (lookup_attribute ("stkparm", attributes))
			{
				error ("`regparm' and `stkparm' are mutually exclusive");
				return 0;
			}
			if (args && TREE_CODE (args) == TREE_LIST)
			{
				tree numofregs = TREE_VALUE (args);
				if (numofregs)
					if (TREE_CODE (numofregs) != INTEGER_CST
					|| TREE_INT_CST_HIGH (numofregs)
					|| TREE_INT_CST_LOW (numofregs) < 1
					|| TREE_INT_CST_LOW (numofregs) > M68K_MAX_REGPARM)
					{
						error ("invalid argument to `regparm' attribute");
						return 0;
					}
			}
			return 1;
		}
		if (is_attribute_p ("stkparm", identifier))
		{
			if (lookup_attribute ("regparm", attributes))
			{
				error ("`regparm' and `stkparm' are mutually exclusive");
				return 0;
			}
			return 1;
		}
		if (is_attribute_p ("stackext", identifier))
		{
			if (lookup_attribute ("interrupt", attributes))
			{
				error ("`stackext' and `interrupt' are mutually exclusive");
				return 0;
			}
			return 1;
		}
		if (is_attribute_p ("interrupt", identifier))
		{
			if (lookup_attribute ("stackext", attributes))
			{
				error ("`stackext' and `interrupt' are mutually exclusive");
				return 0;
			}
			return 1;
		}
		if (is_attribute_p ("saveds", identifier))
		{
			return 1;
		}
	}
	return 0;
}


/* Stack checking and automatic extension support.  */

void
amigaos_prologue_begin_hook (stream, fsize)
     FILE *stream;
     int fsize;
{
  if (TARGET_STACKCHECK)
    {
      if (fsize < 256)
    asm_fprintf (stream, "\tcmpl %s,%Rsp\n"
                 "\tjcc 0f\n"
                 "\tjra %U__stkovf\n"
                 "\t0:\n",
             (flag_pic == 3 ? "a4@(___stk_limit:W)" :
                      (flag_pic == 4 ? "a4@(___stk_limit:L)" :
                               "___stk_limit")));
      else if (fsize < 0x8000)
    asm_fprintf (stream, "\tmovel #%d:W,%Rd0\n\tjbsr %U__stkchk_d0\n",
             fsize);
      else
    asm_fprintf (stream, "\tmovel #%d,%Rd0\n\tjbsr %U__stkchk_d0\n",
             fsize);
    }
}

void
amigaos_alternate_frame_setup_f (stream, fsize)
     FILE *stream;
     int fsize;
{
  if (fsize < 128)
    asm_fprintf (stream, "\tcmpl %s,%Rsp\n"
             "\tjcc 0f\n"
             "\tmoveq #%d,%Rd0\n"
             "\tmoveq #0,%Rd1\n"
             "\tjbsr %U__stkext_f\n"
             "0:\tlink %Ra5,#%d:W\n",
         (flag_pic == 3 ? "a4@(___stk_limit:W)" :
                  (flag_pic == 4 ? "a4@(___stk_limit:L)" :
                           "___stk_limit")),
         fsize, -fsize);
  else if (fsize < 0x8000)
    asm_fprintf (stream, "\tmovel #%d:W,%Rd0\n\tjbsr %U__link_a5_d0_f\n",
         fsize);
  else
    asm_fprintf (stream, "\tmovel #%d,%Rd0\n\tjbsr %U__link_a5_d0_f\n",
         fsize);
}

void
amigaos_alternate_frame_setup (stream, fsize)
     FILE *stream;
     int fsize;
{
  if (! fsize)
    asm_fprintf (stream, "\tcmpl %s,%Rsp\n"
             "\tjcc 0f\n"
             "\tmoveq #0,%Rd0\n"
             "\tmoveq #0,%Rd1\n"
             "\tjbsr %U__stkext_f\n"
             "0:\n",
         (flag_pic == 3 ? "a4@(___stk_limit:W)" :
                  (flag_pic == 4 ? "a4@(___stk_limit:L)" :
                           "___stk_limit")));
  else if (fsize + 4 < 128)
    asm_fprintf (stream, "\tcmpl %s,%Rsp\n"
             "\tjcc 0f\n"
             "\tmoveq #%d,%Rd0\n"
             "\tmoveq #0,%Rd1\n"
             "\tjbsr %U__stkext_f\n"
             "0:\taddw #%d,%Rsp\n",
         (flag_pic == 3 ? "a4@(___stk_limit:W)" :
                  (flag_pic == 4 ? "a4@(___stk_limit:L)" :
                           "___stk_limit")),
         fsize + 4, -(fsize + 4));
  else if (fsize + 4 < 0x8000)
    asm_fprintf (stream, "\tmovel #%d:W,%Rd0\n\tjbsr %U__sub_d0_sp_f\n",
         fsize + 4);
  else
    asm_fprintf (stream, "\tmovel %0I%d,%Rd0\n\tjbsr %U__sub_d0_sp_f\n",
         fsize + 4);
}

static rtx
gen_stack_management_call (stack_pointer, arg, func)
     rtx stack_pointer;
     rtx arg;
     char *func;
{
  rtx call_insn, call, seq, name;
  start_sequence ();

  /* Move arg to d0.  */
  emit_move_insn (gen_rtx (REG, SImode, 0), arg);

  /* Generate the function reference.  */
  name = gen_rtx (SYMBOL_REF, Pmode, func);
  SYMBOL_REF_FLAG (name) = 1;
  /* If optimizing, put it in a psedo so that several loads can be merged
     into one.  */
  if (optimize && ! flag_no_function_cse)
    name = copy_to_reg (name);

  /* Generate the function call.  */
  call = gen_rtx (CALL, VOIDmode, gen_rtx (MEM, FUNCTION_MODE, name),
          const0_rtx);
  /* If we are doing stack extension, notify about the sp change.  */
  if (stack_pointer)
    call = gen_rtx (SET, VOIDmode, stack_pointer, call);

  /* Generate the call instruction.  */
  call_insn = emit_call_insn (call);
  /* Stack extension does not change memory in an unpredictable way.  */
  CONST_CALL_P (call_insn) = 1;
  /* We pass an argument in d0.  */
  CALL_INSN_FUNCTION_USAGE (call_insn) = gen_rtx (EXPR_LIST, VOIDmode,
    gen_rtx (USE, VOIDmode, gen_rtx (REG, SImode, 0)), 0);

  seq = gen_sequence ();
  end_sequence ();
  return seq;
}

rtx
gen_stack_cleanup_call (stack_pointer, sa)
     rtx stack_pointer;
     rtx sa;
{
  return gen_stack_management_call (stack_pointer, sa, "__move_d0_sp");
}

void
amigaos_alternate_allocate_stack (operands)
     rtx *operands;
{
  if (TARGET_STACKEXTEND)
    emit_insn ((rtx)gen_stack_management_call (stack_pointer_rtx, operands[1],
                           "__sub_d0_sp"));
  else
    {
      if (TARGET_STACKCHECK)
    emit_insn ((rtx)gen_stack_management_call (0, operands[1],
                           "__stkchk_d0"));
      anti_adjust_stack (operands[1]);
    }
  emit_move_insn (operands[0], virtual_stack_dynamic_rtx);
}

/* begin-GG-local: explicit register specification for parameters */

/* Initialize a variable CUM of type CUMULATIVE_ARGS
   for a call to a function whose data type is FNTYPE.
   For a library call, FNTYPE is 0.  */

void amigaos_init_cumulative_args(CUMULATIVE_ARGS *cum, tree fntype)
{
	cum->last_arg_reg = -1;
	cum->regs_already_used = 0;
	if (fntype)
	{
		if (lookup_attribute ("stkparm", TYPE_ATTRIBUTES (fntype)))
		{
			cum->num_of_regs = 0;
		}
		else
		{
			tree ratree = lookup_attribute ("regparm", TYPE_ATTRIBUTES (fntype));
			if (ratree)
			{
				cum->num_of_regs = m68k_regparm ? m68k_regparm : M68K_DEFAULT_REGPARM;
				if (TREE_VALUE (ratree) && TREE_CODE (TREE_VALUE (ratree)) == TREE_LIST)
				{
					tree num_of_regs = TREE_VALUE (TREE_VALUE (ratree));
					cum->num_of_regs =
						num_of_regs ? TREE_INT_CST_LOW (num_of_regs) :
						(m68k_regparm ? m68k_regparm : M68K_DEFAULT_REGPARM);
				}
			}
			else
			{
				cum->num_of_regs = m68k_regparm;
			}
		}
		cum->formal_type=TYPE_ARG_TYPES(fntype);
	}
	else /* Libcall.  */
	{
		cum->num_of_regs = 0;
		cum->formal_type=0;
	}

	if (cum->num_of_regs)
	{
		/* If this is a vararg call, put all arguments on stack.  */
		tree param, next_param;
		for (param = TYPE_ARG_TYPES (fntype); param; param = next_param)
		{
			next_param = TREE_CHAIN (param);
			if (!next_param && TREE_VALUE (param) != void_type_node)
				cum->num_of_regs = 0;
		}
	}

#if ! defined (PCC_STATIC_STRUCT_RETURN) && defined (STRUCT_VALUE_REGNUM)
	/* If return value is a structure, and we pass the buffer address in a
	** register, we can't use this register for our own purposes.
	** FIXME: Something similar would be useful for static chain.  */
	if (fntype && aggregate_value_p (TREE_TYPE (fntype)))
		cum->regs_already_used |= (1 << STRUCT_VALUE_REGNUM);
#endif
}

/* Update the data in CUM to advance over an argument.  */

void
amigaos_function_arg_advance(CUMULATIVE_ARGS *cum)
{
  	if (cum->last_arg_reg != -1)
    {
      	int count;
      	for (count = 0; count < cum->last_arg_len; count++)
			cum->regs_already_used |= (1 << (cum->last_arg_reg + count));
      	cum->last_arg_reg = -1;
    }

  	if (cum->formal_type)
    	cum->formal_type = TREE_CHAIN((tree)cum->formal_type);
}

/* A C expression that controls whether a function argument is passed
   in a register, and which register. */

struct rtx_def *
amigaos_function_arg(CUMULATIVE_ARGS *cum, enum machine_mode mode,
  tree type)
{
  tree asmtree;

  if (cum->formal_type && TREE_VALUE((tree)cum->formal_type)
      && (asmtree=lookup_attribute("asm",
            TYPE_ATTRIBUTES(TREE_VALUE((tree)cum->formal_type)))))
    {
      int i;
#if 0
      /* See c-decl.c/push_parm_decl for an explanation why this doesn't work.
       */
      cum->last_arg_reg=TREE_INT_CST_LOW(TREE_VALUE(TREE_VALUE(asmtree)));
#else
      cum->last_arg_reg=TREE_INT_CST_LOW(TREE_VALUE(asmtree));
#endif
      cum->last_arg_len=HARD_REGNO_NREGS(cum->last_arg_reg, mode);

      for (i=0; i<cum->last_arg_len; i++)
    if (cum->regs_already_used & (1 << cum->last_arg_reg+i))
      {
        error("two parameters allocated for one register");
        break;
      }
      return gen_rtx(REG, mode, cum->last_arg_reg);
    }
  else
  	{
	  if (cum->num_of_regs)
	    {
	      int regbegin = -1, altregbegin = -1, len;

	      /* FIXME: The last condition below is a workaround for a bug.  */
	      if (TARGET_68881 && FLOAT_MODE_P (mode) &&
		  GET_MODE_UNIT_SIZE (mode) <= 12 &&
		  (GET_MODE_CLASS (mode) != MODE_COMPLEX_FLOAT || mode == SCmode))
		{
		  regbegin = 16; /* FPx */
		  len = GET_MODE_NUNITS (mode);
		}
	      /* FIXME: Two last conditions below are workarounds for bugs.  */
	      else if (INTEGRAL_MODE_P (mode) && mode !=CQImode && mode != CHImode)
		{
		  if (POINTER_TYPE_P (type))
		    regbegin = 8; /* Ax */
		  else
		    regbegin = 0; /* Dx */
		  altregbegin = 8 - regbegin;
		  len = (GET_MODE_SIZE (mode) + (UNITS_PER_WORD - 1)) / UNITS_PER_WORD;
		}

	      if (regbegin != -1)
		{
		  int reg;
		  long mask;

look_for_reg:
		  mask = 1 << regbegin;
		  for (reg = 0; reg < cum->num_of_regs; reg++, mask <<= 1)
		    if (!(cum->regs_already_used & mask))
		      {
			int end;
			for (end = reg; end < cum->num_of_regs && end < reg + len;
			     end++, mask <<= 1)
			  if (cum->regs_already_used & mask)
			    break;
			if (end == reg + len)
			  {
			    cum->last_arg_reg = reg + regbegin;
			    cum->last_arg_len = len;
			    break;
			  }
		      }

		  if (reg == cum->num_of_regs && altregbegin != -1)
		    {
		      regbegin = altregbegin;
		      altregbegin = -1;
		      goto look_for_reg;
		    }
		}

	      if (cum->last_arg_reg != -1)
		return gen_rtx (REG, mode, cum->last_arg_reg);
	    }
	  return 0;
  	}
}

/* Return zero if the attributes on TYPE1 and TYPE2 are incompatible,
   one if they are compatible, and two if they are nearly compatible
   (which causes a warning to be generated). */

int comp_amigaos_type_attributes(tree type1, tree type2)
{
	/* Functions or methods are incompatible if they specify mutually
	exclusive ways of passing arguments.  */
	if (TREE_CODE (type1) == FUNCTION_TYPE || TREE_CODE (type1) == METHOD_TYPE)
	{
		tree arg1, arg2;
		if (!! lookup_attribute ("stkparm", TYPE_ATTRIBUTES (type1)) !=
		!! lookup_attribute ("stkparm", TYPE_ATTRIBUTES (type2))
		|| !! lookup_attribute ("regparm", TYPE_ATTRIBUTES (type1)) !=
		!! lookup_attribute ("regparm", TYPE_ATTRIBUTES (type2)))
			return 0; /* 'regparm' and 'stkparm' are mutually exclusive.  */

		arg1 = lookup_attribute ("regparm", TYPE_ATTRIBUTES (type1));
		arg2 = lookup_attribute ("regparm", TYPE_ATTRIBUTES (type2));
		if (arg1 && arg2)
		{
			int num1 = 0, num2 = 0;
			if (TREE_VALUE (arg1) && TREE_CODE (TREE_VALUE (arg1)) == TREE_LIST)
			{
				tree numofregs = TREE_VALUE (TREE_VALUE (arg1));
				if (numofregs)
					num1 = TREE_INT_CST_LOW (numofregs);
			}
			if (TREE_VALUE (arg2) && TREE_CODE (TREE_VALUE (arg2)) == TREE_LIST)
			{
				tree numofregs = TREE_VALUE (TREE_VALUE (arg2));
				if (numofregs)
					num2 = TREE_INT_CST_LOW (numofregs);
			}
			if (num1 != num2)
				return 0; /* Different numbers, or no number in one type.  */
		}

		arg1=TYPE_ARG_TYPES(type1);
		arg2=TYPE_ARG_TYPES(type2);
		for (; arg1 && arg2; arg1=TREE_CHAIN(arg1), arg2=TREE_CHAIN(arg2))
		{
			if (TREE_VALUE(arg1) && TREE_VALUE(arg2))
			{
				tree asm1, asm2;
				asm1=lookup_attribute("asm", TYPE_ATTRIBUTES(TREE_VALUE(arg1)));
				asm2=lookup_attribute("asm", TYPE_ATTRIBUTES(TREE_VALUE(arg2)));
				if (asm1 && asm2)
				{
					if (TREE_INT_CST_LOW(TREE_VALUE(asm1)) != TREE_INT_CST_LOW(TREE_VALUE(asm2)))
						return 0; /* Two different registers specified. */
				}
				else if (asm1 || asm2)
					return 0; /* "asm" used in only one type. */
			}
		}
	}
	return 1;
}

/* end-GG-local */


/* support some of the StormC-pragmas. */
/* Markus Poellmann for StormC. */
int pragmapriority = 8;
/* I love macros. :-(
** But the macro is necessary, because the yylex-tokentype-defines
** are different for C and C++.
int handle_pragma(FILE *file, tree t)
{
    int retval = 0;
    int pvalue = 0;
    char *pname;

    if (TREE_CODE (t) != IDENTIFIER_NODE)
      return 0;

    pname = IDENTIFIER_POINTER (t);
    if (strcmp (pname, "priority") == 0)
    {
        int token;
        token = yylex ();
        if (token != CONSTANT  ||  TREE_CODE (yylval.ttype) != INTEGER_CST)
        {
            error ("invalid `#pragma priority'");
            printf("token=%d\n", token);
            return 0;
        }
        pvalue = TREE_INT_CST_LOW (yylval.ttype);

        retval = 1;
        printf("pragma prioritiy %d!!\n", pvalue);
    }
    return retval;
}
*/
