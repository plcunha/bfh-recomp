// 008279ad FUN_008279ad [[008279ad, 00827a21]]

undefined4 FUN_008279ad(undefined4 param_1,undefined4 *param_2)

{
  char cVar1;
  int iVar2;
  undefined4 uStack_28;
  undefined4 uStack_24;
  undefined4 uStack_20;
  undefined4 uStack_1c;
  undefined4 uStack_18;
  undefined4 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  uStack_8 = 0;
  uStack_28 = 0;
  uStack_24 = 0;
  uStack_20 = 0;
  uStack_1c = 0;
  uStack_18 = 0;
  uStack_14 = 0;
  uStack_10 = 0;
  uStack_c = 0;
  iVar2 = FUN_00829860(param_1);
  if ((iVar2 != 0) && (cVar1 = FUN_00848288(&uStack_28), cVar1 != '\0')) {
    param_2[1] = uStack_24;
    param_2[6] = uStack_8;
    param_2[3] = uStack_1c;
    *param_2 = uStack_28;
    param_2[2] = uStack_20;
    param_2[4] = uStack_14;
    param_2[5] = uStack_18;
    return 1;
  }
  return 0;
}


