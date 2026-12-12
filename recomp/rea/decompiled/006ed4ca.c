// 006ed4ca FUN_006ed4ca [[006ed4ca, 006ed4f6]]

undefined4 __fastcall FUN_006ed4ca(int param_1)

{
  int iVar1;
  int *piVar2;
  undefined4 uVar3;
  
  iVar1 = (**(code **)(*(int *)(param_1 + 4) + 0x84))(0);
  if (iVar1 == 0) {
    return 0xffffffff;
  }
  piVar2 = (int *)(**(code **)(*(int *)(param_1 + 4) + 0x84))(0);
                    /* WARNING: Could not recover jumptable at 0x006ed4f4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar3 = (**(code **)(*piVar2 + 0x60))();
  return uVar3;
}


