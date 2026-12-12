// 007d565a FUN_007d565a [[007d565a, 007d56c1]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d565a(int param_1,int param_2)

{
  int *piVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  
  piVar1 = *(int **)(param_1 + 0x10);
  if (*_DAT_0112e694 == 1) {
    uVar3 = 0;
    *(undefined4 *)(param_1 + 0x68) = *(undefined4 *)(param_1 + 100);
    uVar2 = 0x800;
LAB_007d5677:
    (**(code **)(*piVar1 + 0x54))(uVar2,uVar3);
    return;
  }
  if (*_DAT_0112e690 == 1) {
    *(undefined4 *)(param_1 + 0x68) = 0;
    uVar3 = 0x800;
    uVar2 = 0;
    goto LAB_007d5677;
  }
  if (param_2 < 1) {
    if ((piVar1[5] & 0x800U) == 0) goto LAB_007d56ba;
    uVar3 = 0x800;
    uVar2 = 0;
  }
  else {
    if ((piVar1[5] & 0x800U) != 0) goto LAB_007d56ba;
    uVar3 = 0;
    uVar2 = 0x800;
  }
  (**(code **)(*piVar1 + 0x54))(uVar2,uVar3);
LAB_007d56ba:
  *(int *)(param_1 + 0x68) = param_2;
  return;
}


