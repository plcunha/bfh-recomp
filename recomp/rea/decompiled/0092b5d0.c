// 0092b5d0 FUN_0092b5d0 [[0092b5d0, 0092b625]]

undefined4 __thiscall FUN_0092b5d0(int *param_1,int param_2)

{
  int *piVar1;
  int iVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  
  piVar1 = (int *)param_1[0x10];
  if (piVar1 != (int *)0x0) {
    iVar2 = (**(code **)(*piVar1 + 0x78))();
    if (param_2 == 1) {
      if (1 < iVar2) {
        (**(code **)(*piVar1 + 0x70))(iVar2 + -1);
        goto LAB_0092b618;
      }
      uVar4 = 0;
      uVar3 = 1;
    }
    else {
      uVar4 = 1;
      if (1 < iVar2) {
        (**(code **)(*piVar1 + 0x70))(1);
        goto LAB_0092b618;
      }
      uVar3 = 0;
    }
    (**(code **)(*param_1 + 0x54))(uVar3,uVar4);
  }
LAB_0092b618:
  FUN_0091cb1d();
  return 1;
}


