/*$Id: u_lang.cc 2018/05/27 $ -*- C++ -*-
 * Copyright (C) 2006 Albert Davis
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
 */
// testing=script 2015.01.27
#include "globals.h"
#include "u_lang.h"
#include "c_comand.h"
#include "d_dot.h"
#include "d_coment.h"
#include "e_subckt.h"
#include "e_model.h"
#include "e_node.h"
/*--------------------------------------------------------------------------*/
LANGUAGE::~LANGUAGE()
{
  if (OPT::language == this) {
    OPT::language = nullptr;
  }else{
  }
}
/*--------------------------------------------------------------------------*/
void LANGUAGE::parse_top_item(CS& cmd, CARD_LIST* Scope)
{
  cmd.get_line(I_PROMPT);
  CMD::cmdproc(cmd, Scope);
}
/*--------------------------------------------------------------------------*/
CARD* LANGUAGE::parse_node(CS&, NODE* n) const
{
  delete n;
  throw Exception(name() + " does not support nodes");
}
/*--------------------------------------------------------------------------*/
const CARD* LANGUAGE::find_proto(const std::string& Name, const CARD* Scope)
{
  const CARD* p = nullptr;
  if (Scope) { // got here by new__instance
    try {
      if (Name == "") {
	p = Scope->subckt()->back();
      }else{
	p = Scope->rfind_looking_out(Name);
      }
    }catch (Exception_Cant_Find& e) {
      assert(!p);
    }
  }else{ // got here by paramset or model, or top level..
    CARD_LIST::const_reverse_iterator i = CARD_LIST::card_list.rfind_(Name);
    if (i != CARD_LIST::card_list.rend()) {
      p = *i;
    }else{
      assert(!p);
    }
  }
  
  if (p) {
    return p;
  }else if ((p = command_dispatcher[Name])) {
    return p;
  }else if ((p = device_dispatcher[Name])) {
    return p;
  }else if ((p = model_dispatcher[Name])) {
    return p;
#if 0
  }else if ((p = discipline_dispatcher[Name])) {
    return p;
#endif
  }else{
    assert(!p);
    std::string s;
    /* */if (Umatch(Name, "b{uild} "))      {untested(); s = "build";}
    else if (Umatch(Name, "del{ete} "))     {		 s = "delete";}
    else if (Umatch(Name, "fo{urier} "))    {untested(); s = "fourier";}
    else if (Umatch(Name, "gen{erator} "))  {		 s = "generator";}
    else if (Umatch(Name, "inc{lude} "))    {untested(); s = "include";}
    else if (Umatch(Name, "l{ist} "))       {untested(); s = "list";}
    else if (Umatch(Name, "m{odify} "))     { s = "modify";}
    else if (Umatch(Name, "opt{ions} "))    {            s = "options";}
    else if (Umatch(Name, "par{ameter} "))  {untested(); s = "param";}
    else if (Umatch(Name, "pr{int} "))      {untested(); s = "print";}
    else if (Umatch(Name, "q{uit} "))       {untested(); s = "quit";}
    else if (Umatch(Name, "st{atus} "))     {            s = "status";}
    else if (Umatch(Name, "te{mperature} ")){untested(); s = "temperature";}
    else if (Umatch(Name, "tr{ansient} "))  {            s = "transient";}
    else if (Umatch(Name, "!"))		    {itested();  s = "system";}
    else if (Umatch(Name, "<"))		    {untested(); s = "<";}
    else if (Umatch(Name, ">"))		    {untested(); s = ">";}
    else{ /* no shortcut available */
      s = Name;
    }
    if ((p = command_dispatcher[s])) {
      return p;
    }else{
      return nullptr;
    }
  }
}
/*--------------------------------------------------------------------------*/
void LANGUAGE::new__instance(CS& cmd, BASE_SUBCKT* Owner, CARD_LIST* Scope)
{
  if (cmd.is_end()) {itested();
    // nothing
  }else{
    std::string type = find_type_in_string(cmd);
    if (const CARD* proto = find_proto(type, Owner)) {
      if (CARD* new_instance = proto->clone_instance()) {
	new_instance->set_owner(Owner);
	CARD* x = parse_item(cmd, new_instance);
	if (x) {
	  assert(Scope);
	  Scope->push_back(x);
	}else{
	}
      }else{
	cmd.warn(bDANGER, type + ": incomplete prototype");
      }
    }else{
      cmd.warn(bDANGER, type + ": no match in " + name() + " language");
    }
  }
}
/*--------------------------------------------------------------------------*/
CARD* LANGUAGE::parse_item(CS& cmd, CARD* c)
{
  // See Stroustrup 15.4.5
  // If you can think of a better way, tell me.
  // It must be in the LANGUAGE class, not CARD.

  assert(c);
  if (c->is_device()){
    assert(dynamic_cast<COMPONENT*>(c));
    return parse_instance(cmd, prechecked_cast<COMPONENT*>(c));
  }else if (BASE_SUBCKT* s = dynamic_cast<BASE_SUBCKT*>(c)) { untested();
    return parse_module(cmd, s);
  }else if (MODEL_CARD* m = dynamic_cast<MODEL_CARD*>(c)) {untested();
    return parse_paramset(cmd, m);
  }else if (NODE* n = dynamic_cast<NODE*>(c)) {
    return parse_node(cmd, n);
  }else if (DEV_COMMENT* com = dynamic_cast<DEV_COMMENT*>(c)) {
    return parse_comment(cmd, com);
  }else if (CMD* cc = dynamic_cast<CMD*>(c)) {
    return parse_command(cmd, cc);
  }else if (DEV_DOT* d = dynamic_cast<DEV_DOT*>(c)) {
    CARD* xx = parse_command(cmd, d);
  //   assert(xx = d); // for now.
  //   d->set(""); // HACK.
    return xx;
  }else{untested();
    incomplete();
    unreachable();
    return nullptr;
  }
}
/*--------------------------------------------------------------------------*/
void LANGUAGE::print_item(OMSTREAM& o, const CARD* c)
{
  // See Stroustrup 15.4.5
  // If you can think of a better way, tell me.
  // It must be in the LANGUAGE class, not CARD.

  assert(c);
  if (c->is_device()){
    assert(dynamic_cast<const COMPONENT*>(c));
    print_instance(o, prechecked_cast<const COMPONENT*>(c));
  }else if (const BASE_SUBCKT* s = dynamic_cast<const BASE_SUBCKT*>(c)) {
    print_module(o, s);
  }else if (const NODE* n = dynamic_cast<const NODE*>(c)) {
    print_node(o, n);
  }else if (const MODEL_CARD* m = dynamic_cast<const MODEL_CARD*>(c)) {
    print_paramset(o, m);
  }else if (const DEV_COMMENT* com = dynamic_cast<const DEV_COMMENT*>(c)) {
    print_comment(o, com);
  }else if (const CMD* cc = dynamic_cast<const CMD*>(c)) {itested();
    print_command(o, cc);
  }else if (const DEV_DOT* d = dynamic_cast<const DEV_DOT*>(c)) {itested();
    print_command(o, d);
  }else if (dynamic_cast<const CMD*>(c)) {itested();
    incomplete();
    // print_command(o, d);
  }else{itested();
    incomplete();
    unreachable();
  }
}
/*--------------------------------------------------------------------------*/
OMSTREAM& operator<<(OMSTREAM& o, LANGUAGE* x)
{
  if (x) {
    return (o << x->name());
  }else{untested();
    return (o << "none");
  }
}
/*--------------------------------------------------------------------------*/
bool Get(CS& cmd, const std::string& key, LANGUAGE** val)
{
  if (cmd.umatch(key + " {=}")) {
    LANGUAGE* lang = language_dispatcher[cmd];
    if (lang) {
      *val = lang;
    }else{untested();
      std::string choices;
      for(DISPATCHER<LANGUAGE>::const_iterator
	  i = language_dispatcher.begin(); i != language_dispatcher.end(); ++i) {untested();
	if (i->second) {untested();
	  choices += i->first + ' ';
	}else{untested();
	}
      }
      cmd.warn(bWARNING, "need a language (" + choices + ")");
    }
    return true;
  }else{
    return false;
  }
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
// vim:ts=8:sw=2:noet:
