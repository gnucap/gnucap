/*                 -*- C++ -*-
 * Copyright (C) 2001 Albert Davis
 *               2026 Felix Salfelder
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
 * Base class for commons aka shared data
 */
/*--------------------------------------------------------------------------*/
#include "e_common.h"
/*--------------------------------------------------------------------------*/
COMMON::~COMMON()
{
}
/*--------------------------------------------------------------------------*/
void COMMON::attach_common(COMMON*c, COMMON**to)
{
  assert(to);
  trace2("attach", c, *to);

  if (c == *to) {
    // The new and old are the same object.  Do nothing.
  }else if (!c) {
    // There is no new common.  probably a simple element
    detach_common(to);
  }else if (!*to) {
    // No old one, but have a new one.
    unique_common(&c);
    ++(c->_attach_count);
    trace1("++1", c->_attach_count);
    *to = c;
  }else if (c->compare(**to)) {
    // They are different, usually by edit.
    unique_common(&c);
    assert(c != *to);
    assert(*c != **to);
    detach_common(to);
    ++(c->_attach_count);
    trace1("++2", c->_attach_count);
    *to = c;
  }else if (c->_attach_count == 0) {
    // The new and old are identical.
    // Use the old one.
    // The new one is not used anywhere, so throw it away.
    trace1("delete", c->_attach_count);    
    delete c;
  }else if (c->_attach_count == CC_STATIC) { untested();
    // need to cleanup anyway.
    c->detach_next();
  }else{
    trace2("identical", c->_attach_count, *to);
    assert(!c->has_less());
    // The new and old are identical.
    // Use the old one.
    // The new one is also used somewhere else, so keep it.
  }
}
/*--------------------------------------------------------------------------*/
void COMMON::detach_common(COMMON** from)
{
  trace1("detach", *from);
  assert(from);
  if (*from) {
    assert((**from)._attach_count > 0);
    --((**from)._attach_count);
    trace1("--", (**from)._attach_count);
    if ((**from)._attach_count == 0) {
      trace1("delete", (**from)._attach_count);
      unlink_common(*from);
      delete *from;
    }else if ((**from)._attach_count == CC_STATIC) {
      trace1("cleanup", (**from)._attach_count);
      (*from)->detach_next();
    }else{
      trace1("nodelete", (**from)._attach_count);
    }
    *from = nullptr;
  }else{
  }
}
/*--------------------------------------------------------------------------*/
void COMMON::unique_common(COMMON**c)
{
  assert(c);
  assert(*c);

  COMMON* d = *c;

  int ac = (*c)->_attach_count;
  trace1("unique_common", (*c)->_attach_count);

  if(ac == CC_STATIC){
    // static objects are already unique..
    // (and may become invalid)
    // leave them alone
  }else if(!(*c)->has_less()){
  }else if(ac == 0){
    d = COMMON::_commons[*c];
    if(d == *c){
      // assert(d->_attach_count);
    }else{ // 70566
      // using d which is attached to sth else.
      // c is no longer needed.
      assert(d->_attach_count);
      delete *c;
      *c = d;
    }
  }else if(ac > CC_STATIC){
  }else{
    assert(*c == COMMON::_commons[*c]);
    assert(d->_attach_count);
  }

#if 0
  if(d != *c){ untested();
    assert(!(*d < **c) || !(*d == **c));
    assert(!(**c < *d) || !(*d == **c));
    assert(!(**c < *d && *d < **c) || (*d == **c));
    assert(*d == **c);
  }else{ untested();
    assert(*d == **c);
  }
#endif

}
/*--------------------------------------------------------------------------*/
void COMMON::unlink_common(COMMON*c)
{
  trace1("unlink", c->_attach_count);
  assert(c->_attach_count == 0
       ||c->_attach_count == CC_STATIC);
  if(c->has_less()){
    assert(COMMON::_commons.size());
    size_t howmany = COMMON::_commons.unlink(c);
    (void) howmany;
    assert(howmany);
  }else{
  }
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
// vim:ts=8:sw=2:noet:
