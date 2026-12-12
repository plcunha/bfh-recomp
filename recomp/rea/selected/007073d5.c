// 007073d5 FUN_007073d5 [[007073d5, 00707461]]

void __fastcall FUN_007073d5(int param_1)

{
  uint uVar1;
  uint uVar2;
  undefined4 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  if (*(uint *)(param_1 + 0x15c) != 0) {
    uVar1 = *(uint *)(param_1 + 0x15c);
    uVar2 = FUN_008649c7();
    if (uVar1 <= uVar2) {
      FUN_00706d87();
      FUN_007279e3(0);
      *(undefined1 *)(param_1 + 0x72) = 1;
      *(uint *)(param_1 + 0x74) = uVar1;
    }
  }
  FUN_00727945();
  *(undefined1 *)(param_1 + 0x168) = 1;
  uStack_c = 0;
  *(undefined1 *)(param_1 + 0x169) = 0;
  *(undefined2 *)(param_1 + 0x165) = 0;
  *(undefined1 *)(param_1 + 0x167) = 0;
  uStack_14 = 0;
  uStack_10 = 2;
  uStack_8 = 0;
  FUN_00706c74(&uStack_14);
  *(undefined4 *)(param_1 + 0x180) = 0;
  *(undefined1 *)(param_1 + 0x17c) = 0;
  *(undefined1 *)(param_1 + 0x184) = 0;
  return;
}


