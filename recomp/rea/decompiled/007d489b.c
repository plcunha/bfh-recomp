// 007d489b FUN_007d489b [[007d489b, 007d48d2]]

void __fastcall FUN_007d489b(int param_1)

{
  int iVar1;
  int iVar2;
  
  iVar1 = FUN_004032af(0x280);
  if (iVar1 == 0) {
    iVar1 = 0;
  }
  else {
    iVar2 = 0xf;
    do {
      func_0x007d49d0();
      iVar2 = iVar2 + -1;
    } while (-1 < iVar2);
  }
  *(int *)(param_1 + 0x118) = iVar1;
  return;
}


