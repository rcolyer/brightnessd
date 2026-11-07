/////////////////////////////////////////////////////////////////////
//
// RCnix Library, (c) 2016, Ryan A. Colyer
//
/// \file Demangle.h
/// Provides demangling of g++ and clang symbols and types.
/////////////////////////////////////////////////////////////////////

#ifndef RCNIX_DEMANGLE_H

#include "../RC/RStr.h"
#include <cxxabi.h>

namespace RCnix {

/// Demangles one symbol.
RC::RStr DemangleSymbol(RC::RStr mangled) {
  RC::RStr demangled;

  int     status;
  char *realname = abi::__cxa_demangle(mangled.c_str(), 0, 0, &status);

  if (status == 0) {
    demangled = realname;
  }
  else {
    demangled = mangled;
  }
  free(realname);

  return demangled;
}


/// Demangles all symbols found in the string.
RC::RStr DemangleLine(RC::RStr mangled) {
  RC::RStr demangled = mangled;
  bool processed = false;

  size_t left = 0;
  while (left < demangled.size()) {
    size_t test1, test2;
    test1 = demangled.find('(', left);
    test2 = demangled.find('_', left);
    if (test1 < test2) {
      left = test1;
      if (left != demangled.npos) {
        left++;
        size_t right = demangled.find('+', left);
        if (right != demangled.npos) {
          size_t len = right-left;
          RC::RStr tmp = DemangleSymbol(demangled.substr(left, len));
          demangled.replace(left, len, tmp);
          left += tmp.size();
          processed = true;
        }
      }
    }
    else {
      left = test2;
      if (left != demangled.npos) {
        size_t right = demangled.find_first_not_of("_ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890", left);
        if (right == demangled.npos) {
          right = demangled.size();
        }
        size_t len = right-left;
        RC::RStr tmp = DemangleSymbol(demangled.substr(left, len));
        demangled.replace(left, len, tmp);
        left += tmp.size();
        processed = true;
      }
    }
  }

  if (!processed) {
    demangled = DemangleSymbol(mangled);
  }

  return demangled;
}


/// Constructs a full demangled type.  Use with the macros RC_TypeStr or
/// RC_VarType
RC::RStr DemangledType(RC::RStr typeidname, bool is_const, bool is_volatile,
    bool is_lvalue_ref, bool is_rvalue_ref, bool is_function_ptr,
    bool is_member_function) {

  RC::RStr demangled = DemangleSymbol(typeidname);

  RC::RStr modifier;
  if (is_const) { modifier += " const"; }
  if (is_volatile) { modifier += " volatile"; }

  if (is_lvalue_ref) {
    modifier += "&";
  }
  else if (is_rvalue_ref) {
    modifier += "&&";
  }

  size_t pos = demangled.npos;
  if (modifier.size()>0) {
    if (is_member_function) {
      pos = demangled.find("::*");
      if (pos != demangled.npos) {
        pos += 3;
      }
    }
    else if (is_function_ptr) {
      pos = demangled.find("(*)");
      if (pos != demangled.npos) {
        pos += 2;
      }
    }
  }
  if (pos != demangled.npos) {
    demangled.insert(pos, modifier);
    modifier.clear();
  }

  demangled += modifier;

  return demangled;
}


#ifdef CPP11

/// \def RC_TypeStr(x)
/// Returns a RC::RStr of the demangled type of x.
#define RC_TypeStr(...) \
  RCnix::DemangledType(typeid(__VA_ARGS__).name(), \
    std::is_const<std::remove_reference<decltype(__VA_ARGS__)>::type>::value, \
    std::is_volatile \
      <std::remove_reference<decltype(__VA_ARGS__)>::type>::value, \
    std::is_lvalue_reference<decltype(__VA_ARGS__)>::value, \
    std::is_rvalue_reference<decltype(__VA_ARGS__)>::value, \
    std::is_function<std::remove_pointer \
      <std::remove_reference<decltype(__VA_ARGS__)>::type>::type>::value, \
    std::is_member_function_pointer \
      <std::remove_reference<decltype(__VA_ARGS__)>::type>::value)


/// \def RC_VarType(x)
/// Returns a RC::RStr with the expression x and its demangled type,
/// as "x : type".
#define RC_VarType(...) (RC::RStr(#__VA_ARGS__)+" : "+RC_TypeStr(__VA_ARGS__))

/// @cond UNDOC
#define RC_DEBTYPE_HELP(x) << ", " << #x << ": " << RC_TypeStr(x)
/// @endcond

template<class T> auto RC_Type() -> T;

/// \def RC_SimpType(x)
/// Returns a RC::RStr with the simplified type of type x.  e.g., size_t might
/// go to unsigned long.
#define RC_SimpType(...) RC_TypeStr(RCnix::RC_Type<__VA_ARGS__>())


/// \def RC_DEBTYPE
/// Use RC_DEBTYPE(expr1, ..., exprN) for a flushed stderr debug printout of
/// variable names and their types.
/** This uses RC_DEBOUT_STREAM for changing the output.  See RC_DEBOUT.
 */
#define RC_DEBTYPE(...) RC_DEBOUT_STREAM << __FILE__ << ":" << __LINE__ RC_ARGS_EACH(RC_DEBTYPE_HELP,__VA_ARGS__) << std::endl;

/// \def RC_DEBONETYPE(x)
/// Used like RC_DEBTYPE but it takes only one term, and it can start with
/// any character (e.g. *p).
#define RC_DEBONETYPE(...) RC_DEBOUT_STREAM << __FILE__ << ":" << __LINE__ << ", " << #__VA_ARGS__ << ": " << RC_TypeStr(__VA_ARGS__) << std::endl;

/// \def RC_DEBSIMPTYPE(x)
/// Provides a flushed stderr debug printout of the string passed followed by
/// its simplified type.
/** See RC_DEBOUT to change the output.
 */
#define RC_DEBSIMPTYPE(...) RC_DEBOUT_STREAM << __FILE__ << ":" << __LINE__ << ", " << #__VA_ARGS__ << ": " << RC_SimpType(__VA_ARGS__) << std::endl;

#endif // CPP11

}

#endif // RCNIX_DEMANGLE_H
