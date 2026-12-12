// 007d11f5 FUN_007d11f5 [[007d11f5, 007d1226]]

uint __fastcall FUN_007d11f5(int param_1)

{
  uint in_EAX;
  undefined4 uVar1;
  uint uVar2;
  
  if (0 < *(int *)(param_1 + 0xa4)) {
    uVar1 = FUN_0091cb47();
    FUN_00658aed(uVar1);
    uVar2 = FUN_00658005(uVar1);
    return uVar2;
  }
  return in_EAX & 0xffffff00;
}


