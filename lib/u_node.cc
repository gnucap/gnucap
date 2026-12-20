/*                 -*- C++ -*-
 * Copyright (C) 2024 Felix Salfelder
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
 */
#include "u_node.h"
#include "u_sim_data.h"
#include "e_node.h"
/*--------------------------------------------------------------------------*/
bool node_t::node_is_valid(int i)
{
  if (i == INVALID_NODE) { untested();
  }else if (i < 0) { untested();
    unreachable();
  }else if (i >= CKT_BASE::_sim->matrix_nodes()) { untested();
    unreachable();
  }else{
  }
  return i>=0 && i< CKT_BASE::_sim->matrix_nodes();
}
/*--------------------------------------------------------------------------*/
int node_t::to_internal(int n)
{
  if(n == 0){ untested();
    return 0;
  }else if(CKT_BASE::_sim->_nm){
    assert(node_is_valid(n));
    return CKT_BASE::_sim->_nm[n];
  }else{ untested();
    // possibly building map. no need for this
    // (remove later)
    return INVALID_NODE;
  }
}
/*--------------------------------------------------------------------------*/
std::string node_t::short_label()const { itested();
  if (n_()){ itested();
    return n_()->short_label();
  }else if(link()) { untested();
    return link()->short_label();
  }else{ untested();
    return "?????";
  }
}
/*--------------------------------------------------------------------------*/
node_t& node_t::map()
{
  if (_nnn) {
  }else if (_link) {
    _own = false;
    _nnn = root()._nnn;
  }else if(_m==0){itested();
  }else{
    assert(_m == INVALID_NODE);
  }
  if (_nnn) {
    _m = _nnn->matrix_number();
    _link = nullptr;
  }else{
    // incomplete();
  }
  assert(!_nnn | !_link);
  return *this;
} // e_compon.cc:COMPONENT::map_nodes:522
/*--------------------------------------------------------------------------*/
node_t& node_t::link_to(node_t* nn)
{
  assert(nn);
  if(nn != this){
    assert(nn);
    if(_own){ untested();
      delete _nnn;
    }else if(_nnn){
    }else{
    }
    _nnn = nullptr;
    if(!_link){
    }else{
    }
    _link = nn;
  }else if(!_nnn){
    _link = this;
  }else{
  }
  assert(!_nnn | !_link);
  return *this;
}
/*--------------------------------------------------------------------------*/
// slow version. use inlined in SIM_DATA
double node_t::v0() const
{
  assert(m_() >= 0);
  assert(m_() < NODE::_sim->matrix_nodes());
  assert(!m_() || n_() || root().n_());
  assert(!m_() || n_()->m_() == m_());
  //assert(n_()->v0() == NODE::_sim->_v0[m_()]);
  return NODE::_sim->_v0[m_()];
}
/*--------------------------------------------------------------------------*/
// slow version. use inlined in SIM_DATA
COMPLEX node_t::vac() const
{ untested();
  assert(m_() >= 0);
  assert(m_() < NODE::_sim->matrix_nodes());
  assert(!m_() || n_() || root().n_());
  assert(!m_() || n_()->m_() == m_());
  //assert(n_()->v0() == NODE::_sim->_v0[m_()]);
  return NODE::_sim->_ac[m_()];
}
/*--------------------------------------------------------------------------*/
// slow version. use inlined in SIM_DATA
double& node_t::i()
{ untested();
  assert(m_() >= 0);
  assert(m_() <= NODE::_sim->matrix_nodes());
  assert(!m_() || n_() || root().n_());
  assert(!m_() || n_()->m_() == m_());
  //assert(n_()->v0() == NODE::_sim->_v0[m_()]);
  return NODE::_sim->_i[m_()];
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
// vim:ts=8:sw=2:noet:
