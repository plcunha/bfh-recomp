// 007d30cc FUN_007d30cc [[007d30cc, 007d313f]]

void __fastcall FUN_007d30cc(int param_1)

{
  int iVar1;
  undefined4 *puVar2;
  int iVar3;
  
  iVar1 = FUN_004032af(0xc0);
  if (iVar1 == 0) {
    iVar1 = 0;
  }
  else {
    iVar3 = 0xf;
    puVar2 = (undefined4 *)(iVar1 + 8);
    do {
      puVar2[-2] = 0;
      puVar2[-1] = 0;
      *puVar2 = 0;
      puVar2 = puVar2 + 3;
      iVar3 = iVar3 + -1;
    } while (-1 < iVar3);
  }
  *(int *)(param_1 + 0x140) = iVar1;
  iVar1 = FUN_004032af(0x100);
  if (iVar1 == 0) {
    iVar1 = 0;
  }
  else {
    iVar3 = 0xf;
    puVar2 = (undefined4 *)(iVar1 + 4);
    do {
      puVar2[-1] = 0;
      *puVar2 = 0;
      puVar2[1] = 0;
      puVar2[2] = 0x3f800000;
      puVar2[-1] = 0;
      *puVar2 = 0;
      iVar3 = iVar3 + -1;
      puVar2[1] = 0;
      puVar2 = puVar2 + 4;
    } while (-1 < iVar3);
  }
  *(int *)(param_1 + 0x144) = iVar1;
  return;
}


