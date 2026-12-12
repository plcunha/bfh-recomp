// 00746fd7 FUN_00746fd7 [[00746fd7, 00747015]]

void __thiscall FUN_00746fd7(int param_1,int param_2)

{
  int iVar1;
  int *piVar2;
  
  piVar2 = *(int **)(param_1 + 0xc);
  iVar1 = 0;
  while( true ) {
    if (piVar2 == *(int **)(param_1 + 0x10)) {
      return;
    }
    if (param_2 == iVar1) break;
    piVar2 = piVar2 + 1;
    iVar1 = iVar1 + 1;
  }
  if ((undefined4 *)*piVar2 != (undefined4 *)0x0) {
    (*(code *)**(undefined4 **)*piVar2)(1);
  }
  FUN_0074772a(&param_2,piVar2);
  return;
}


