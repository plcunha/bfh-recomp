// 0092cad0 FUN_0092cad0 [[0092cad0, 0092cb03]]

void __thiscall FUN_0092cad0(int param_1,int *param_2)

{
  int *piVar1;
  code *pcVar2;
  
  piVar1 = *(int **)(param_1 + 0x38);
  if (piVar1 == param_2) {
    *(int *)(param_1 + 0x38) = param_2[0xe];
    (**(code **)(*param_2 + 0x168))(0);
  }
  else {
    if (piVar1 == (int *)0x0) {
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
    (**(code **)(*piVar1 + 0x164))(param_2);
  }
  return;
}


