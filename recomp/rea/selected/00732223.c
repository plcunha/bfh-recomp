// 00732223 FUN_00732223 [[00732223, 0073226d]]

undefined4 __thiscall FUN_00732223(int *param_1,int param_2)

{
  int iVar1;
  undefined8 uVar2;
  
  param_1[0x12] = param_2;
  iVar1 = (**(code **)(*param_1 + 0xc))(DAT_00e655b4);
  param_1[6] = iVar1;
  iVar1 = FUN_004032af(0x300);
  if (iVar1 == 0) {
    uVar2 = 0;
  }
  else {
    iVar1 = 3;
    do {
      uVar2 = FUN_0073210c();
      iVar1 = iVar1 + -1;
    } while (-1 < iVar1);
  }
  param_1[0x16] = (int)((ulonglong)uVar2 >> 0x20);
  return 1;
}


