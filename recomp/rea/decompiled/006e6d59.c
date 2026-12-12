// 006e6d59 FUN_006e6d59 [[006e6d59, 006e6dc5]]

void __fastcall FUN_006e6d59(int param_1)

{
  int *piVar1;
  int iVar2;
  
  if (*(int *)(param_1 + 0xb8) != 0) {
    if (*(int *)(param_1 + 0x3c) == 0) {
      iVar2 = 0;
    }
    else {
      iVar2 = *(int *)(*(int *)(param_1 + 0x3c) + 4);
    }
    if ((iVar2 != 0) && (piVar1 = (int *)FUN_00465d6f(), piVar1 != (int *)0x0)) {
      iVar2 = (**(code **)(*piVar1 + 0x4c))();
      if (iVar2 == *(int *)(param_1 + 0xb8)) {
        (**(code **)(*piVar1 + 0x50))(*(undefined4 *)(param_1 + 0xbc));
      }
      (**(code **)(*piVar1 + 0x60))(*(undefined4 *)(param_1 + 0xb8));
    }
    *(undefined4 *)(param_1 + 0xbc) = 0xffffffff;
  }
  return;
}


