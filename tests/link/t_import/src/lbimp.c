/* lbimp.c - the DLL of t_import / t_importg (issue #12): procedures an object file and Declare reach through an
 * import library of the DLL (lbimp.lib). Built by build.sh with mingw-w64 and lbimp32.def / lbimp64.def:
 *   Add  __stdcall, exported as Add (x86: from _Add@8)      Mul  __stdcall, exported as Mul@8 on x86 (decorated)
 *   Sub3 C (cdecl), exported as Sub3                         Neg  __stdcall, exported only by its ordinal (7)
 *   Counter  a variable (DATA) */
int __stdcall Add(int a, int b) { return a + b; }
int __stdcall Mul(int a, int b) { return a * b; }
int Sub3(int a) { return a - 3; }
int __stdcall Neg(int a) { return -a; }
int Counter = 42;
