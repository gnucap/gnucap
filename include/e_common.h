/*$Id: e_card.h  $ -*- C++ -*-
 * Copyright (C) 2001 Albert Davis
 * Author: Albert Davis <aldavis@gnu.org>
 *
 * This file is part of "Gnucap", the Gnu Circuit Analysis Package
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
 * 02110-1301, USA.
 *------------------------------------------------------------------
 * base class for shared data
 */
/*--------------------------------------------------------------------------*/
#ifndef E_COMMON_H
#define E_COMMON_H
/*--------------------------------------------------------------------------*/
#include "e_base.h"
#include "l_pool.h"
/*--------------------------------------------------------------------------*/
enum {CC_STATIC=27342}; // mid-sized arbitrary positive int
// pass this as an argument to a common constructor to mark it as static,
// so it won't be deleted
/*--------------------------------------------------------------------------*/
class COMMON : public CKT_BASE {
protected:
  int _attach_count{0};
  static POOL<COMMON> _commons;
protected:
  explicit COMMON() : CKT_BASE() { untested();}
  explicit COMMON(int i) : CKT_BASE(), _attach_count(i) {}
  explicit COMMON(COMMON const& p) : CKT_BASE(p), _attach_count(0) {}
  ~COMMON();
public:
  static void attach_common(COMMON* c, COMMON** to);
  static void detach_common(COMMON** from);
  static void unique_common(COMMON**);
  static void unlink_common(COMMON*);
  virtual void detach_next() { untested();}

  bool is_shared()const { untested();return _attach_count > 1;}
  virtual int compare(COMMON const&)const = 0;
  bool operator<(COMMON const& x)const { return compare(x) < 0;}
  bool operator>(COMMON const& x)const {untested(); return compare(x) > 0;}
  bool operator==(COMMON const& x)const { return !compare(x);}
  bool operator!=(const COMMON& x)const {return compare(x);}
  virtual bool has_less()const {return false;}
public:
  static void check_pool_consistency() {
#ifdef DEBUG_POOL
    _commons.consistency_check();
#endif
  }
};
/*--------------------------------------------------------------------------*/
/* note on _attach_count ...
 * The int argument is the initial _attach_count (default = 0)
 * Set it to CC_STATIC for static default versions that will never be deleted.
 * Set it to 0 (default) for auto versions, so they can be deleted.
 * A common will not be deleted on a detach if its _attach_count != 0
 * A failed assertion from the common destructor probably means
 * the common is being deleted before a device it is attached to is,
 * without being first detached.
 * This is why ~COMPONENT destroys the subckt explicitly.
 *
 * Static commons (CC_STATIC) must be in file scope, not in function scope,
 * because local statics are deleted first, before any globals.
 * //BUG// possible portability problem.  What is deletion order?
 */
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
#endif
// vim:ts=8:sw=2:noet:
