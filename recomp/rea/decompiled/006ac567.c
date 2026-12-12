// 006ac567 FUN_006ac567 [[006ac567, 006ac5d9]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006ac567(int param_1)

{
  int iVar1;
  
  FUN_00781108();
  iVar1 = param_1 + 0x238;
  (**(code **)(*(int *)(param_1 + 0x194) + 0x38))(iVar1);
  FUN_006af638(iVar1);
  FUN_006af7a1(1);
  if (*(int *)(param_1 + 0x34) != 0) {
    FUN_006b02ae();
  }
  (**(code **)(*_DAT_0116f628 + 0x1b4))(param_1);
  *(undefined4 *)(param_1 + 0x380) = 0;
  FUN_006ae197(*(undefined4 *)(param_1 + 0x40));
  if (*(undefined4 **)(param_1 + 0x284) != (undefined4 *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x006ac5d7. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)**(undefined4 **)(param_1 + 0x284))();
    return;
  }
  return;
}


