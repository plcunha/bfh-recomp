// 006e6c87 FUN_006e6c87 [[006e6c87, 006e6cd6]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006e6c87(int *param_1)

{
  int iVar1;
  
  if (param_1[0x10] == 0) {
    iVar1 = 0;
  }
  else {
    iVar1 = *(int *)(param_1[0x10] + 4);
  }
  if ((iVar1 != 0) && (*(char *)(param_1[4] + 0x327) != '\0')) {
    (**(code **)(*param_1 + 0x38))();
  }
  if (_DAT_01175788 != (int *)0x0) {
    iVar1 = (**(code **)(*param_1 + 0x100))();
    if (iVar1 == 0) {
      (**(code **)(*_DAT_01175788 + 0x30))(param_1[-0x41]);
    }
  }
  return;
}


