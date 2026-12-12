// 007468e4 FUN_007468e4 [[007468e4, 00746983]]

undefined1 __thiscall FUN_007468e4(int param_1,int *param_2)

{
  int *piVar1;
  char cVar2;
  undefined1 uVar3;
  int *piVar4;
  int iStack_8;
  
  piVar1 = param_2;
  iStack_8 = param_1;
  cVar2 = FUN_0072d87b(param_2);
  uVar3 = 0;
  if (cVar2 != '\0') {
    param_2 = (int *)CONCAT31(param_2._1_3_,*(undefined1 *)(param_1 + 0x260));
    (**(code **)(*piVar1 + 0x14))(&param_2,1);
    param_2 = (int *)(*(int *)(param_1 + 600) - *(int *)(param_1 + 0x254) >> 2);
    (**(code **)(*piVar1 + 0x14))(&param_2,4);
    for (piVar4 = *(int **)(param_1 + 0x254); piVar4 != *(int **)(param_1 + 600);
        piVar4 = piVar4 + 1) {
      param_2 = (int *)*piVar4;
      FUN_00694dc4();
      iStack_8 = *(int *)((int)param_2 + 0x24);
      (**(code **)(*piVar1 + 0x14))(&iStack_8,4);
      (**(code **)(*piVar1 + 0x14))((int)param_2 + 0x28,0x40);
    }
    uVar3 = 1;
  }
  return uVar3;
}


