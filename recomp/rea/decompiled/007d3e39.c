// 007d3e39 FUN_007d3e39 [[007d3e39, 007d3ed0]]

void __thiscall FUN_007d3e39(int param_1,undefined4 param_2)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  int iVar3;
  
  FUN_007d10aa(param_2);
  *(undefined4 *)(param_1 + 0xc4) = 0;
  *(undefined4 *)(param_1 + 200) = 0;
  *(undefined4 *)(param_1 + 0xcc) = 0;
  *(undefined4 *)(param_1 + 0xd0) = 0;
  *(undefined4 *)(param_1 + 0xb8) = 0;
  *(undefined4 *)(param_1 + 0xbc) = 0;
  *(undefined4 *)(param_1 + 0xc0) = 0;
  if ((char)param_2 != '\0') {
    *(undefined1 *)(param_1 + 0x114) = 1;
    *(undefined4 *)(param_1 + 0x11c) = 0;
    if (*(int *)(param_1 + 0x118) != 0) {
      iVar3 = 0;
      do {
        uVar2 = FUN_0084f4ff();
        FUN_004128d2(uVar2);
        puVar1 = (undefined4 *)(*(int *)(param_1 + 0x118) + 0xc + iVar3);
        puVar1[3] = 0x3f800000;
        iVar3 = iVar3 + 0x28;
        *puVar1 = 0;
        puVar1[1] = 0;
        puVar1[2] = 0;
        *(undefined1 *)(*(int *)(param_1 + 0x118) + -0xc + iVar3) = 0;
      } while (iVar3 < 0x280);
    }
  }
  return;
}


