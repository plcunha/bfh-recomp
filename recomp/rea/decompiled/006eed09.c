// 006eed09 FUN_006eed09 [[006eed09, 006eed43]]

undefined4 __thiscall FUN_006eed09(int param_1,uint param_2)

{
  int iVar1;
  undefined4 uVar2;
  
  if (*(int *)(param_1 + 0x24) == 0) {
    uVar2 = 0xffffffff;
  }
  else {
    if ((int)param_2 < 0) {
      param_2 = 0;
    }
    iVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xfc))();
    if (param_2 < (uint)(*(int *)(iVar1 + 8) - *(int *)(iVar1 + 4) >> 2)) {
      uVar2 = *(undefined4 *)(*(int *)(iVar1 + 4) + param_2 * 4);
    }
    else {
      uVar2 = 0;
    }
  }
  return uVar2;
}


