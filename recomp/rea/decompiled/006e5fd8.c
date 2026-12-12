// 006e5fd8 FUN_006e5fd8 [[006e5fd8, 006e5fe8]]

undefined4 __fastcall FUN_006e5fd8(int param_1)

{
  int iVar1;
  
  iVar1 = *(int *)(param_1 + 0x10);
  if (iVar1 != 0) {
    return CONCAT31((int3)((uint)iVar1 >> 8),*(undefined1 *)(iVar1 + 0x340));
  }
  return 0;
}


