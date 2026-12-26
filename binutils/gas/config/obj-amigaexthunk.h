/* obj-amigahunk.h, AmigaOS extended hunk object file format for gas, the assembler.
   Copyright (C) 1989, 1990, 1991, 1992, 1993 Free Software Foundation, Inc.
   Markus Poellmann for StormC

   This file is part of GAS, the GNU Assembler.

   GAS is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as
   published by the Free Software Foundation; either version 2,
   or (at your option) any later version.

   GAS is distributed in the hope that it will be useful, but
   WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See
   the GNU General Public License for more details.

   You should have received a copy of the GNU General Public
   License along with GAS; see the file COPYING.  If not, write
   to the Free Software Foundation, 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA. */

/* Tag to validate an amiga object file format processing */
#define OBJ_AMIGAHUNK 1

//#define obj_symbol_new_hook(s)  {;}
//#define EMIT_SECTION_SYMBOLS        0
#define AOUT_STABS

#include "obj-coff.h"
#include "bfd/libamiga.h"


