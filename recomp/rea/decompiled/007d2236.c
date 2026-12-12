// 007d2236 FUN_007d2236 [[007d2236, 007d230b]]

void __thiscall FUN_007d2236(int param_1,undefined4 param_2)

{
  undefined4 uVar1;
  undefined4 *puVar2;
  int iVar3;
  int iVar4;
  
  FUN_007d10aa(param_2);
  *(undefined4 *)(param_1 + 0xbc) = 0;
  *(undefined4 *)(param_1 + 0xc0) = 0;
  *(undefined4 *)(param_1 + 0xc4) = 0;
  *(undefined4 *)(param_1 + 0xe0) = 0;
  *(undefined4 *)(param_1 + 0xe4) = 0;
  *(undefined4 *)(param_1 + 0xe8) = 0;
  *(undefined4 *)(param_1 + 200) = 0;
  *(undefined4 *)(param_1 + 0xcc) = 0;
  *(undefined4 *)(param_1 + 0xd0) = 0;
  *(undefined4 *)(param_1 + 0xec) = 0;
  *(undefined4 *)(param_1 + 0xf0) = 0;
  *(undefined4 *)(param_1 + 0xf4) = 0;
  *(undefined4 *)(param_1 + 0xf8) = 0;
  *(undefined4 *)(param_1 + 0xfc) = 0;
  *(undefined4 *)(param_1 + 0x100) = 0;
  *(undefined4 *)(param_1 + 0x11c) = 0;
  *(undefined4 *)(param_1 + 0xd4) = 0;
  *(undefined4 *)(param_1 + 0xd8) = 0;
  *(undefined4 *)(param_1 + 0xdc) = 0;
  *(undefined1 *)(param_1 + 0x248) = 0;
  if ((char)param_2 != '\0') {
    *(undefined1 *)(param_1 + 0x249) = 1;
    *(undefined1 *)(param_1 + 0x234) = 1;
    *(undefined4 *)(param_1 + 0x148) = 0;
    if (*(int *)(param_1 + 0x140) != 0) {
      iVar3 = 0;
      iVar4 = 0;
      do {
        uVar1 = FUN_0084f4ff();
        FUN_004128d2(uVar1);
        puVar2 = (undefined4 *)(*(int *)(param_1 + 0x144) + iVar3);
        puVar2[3] = 0x3f800000;
        iVar4 = iVar4 + 0xc;
        iVar3 = iVar3 + 0x10;
        *puVar2 = 0;
        puVar2[1] = 0;
        puVar2[2] = 0;
      } while (iVar4 < 0xc0);
    }
  }
  return;
}


