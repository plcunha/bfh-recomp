// 0065b11c FUN_0065b11c [[0065b11c, 0065b131]]

undefined4 __fastcall FUN_0065b11c(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 400) != 0) {
                    /* WARNING: Could not recover jumptable at 0x0065b12d. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)**(undefined4 **)(param_1 + 400))();
    return uVar1;
  }
  return 0;
}


