// 006e6dc6 FUN_006e6dc6 [[006e6dc6, 006e6e11]]

undefined4 __fastcall FUN_006e6dc6(int param_1)

{
  int *piVar1;
  int iVar2;
  
  if (*(int *)(param_1 + 0x3c) == 0) {
    iVar2 = 0;
  }
  else {
    iVar2 = *(int *)(*(int *)(param_1 + 0x3c) + 4);
  }
  if ((((iVar2 != 0) && (piVar1 = (int *)FUN_00465d6f(), piVar1 != (int *)0x0)) &&
      (*(int *)(param_1 + 0xb8) != 0)) &&
     (iVar2 = (**(code **)(*piVar1 + 0x4c))(), iVar2 == *(int *)(param_1 + 0xb8))) {
    return 1;
  }
  return 0;
}


