// 008272d2 FUN_008272d2 [[008272d2, 00827373]]

void FUN_008272d2(void)

{
  int *piVar1;
  undefined2 uVar2;
  undefined4 uVar3;
  int extraout_ECX;
  int iVar4;
  int unaff_EBP;
  undefined4 *puVar5;
  
  FUN_008adf90(0x38);
  uVar3 = *(undefined4 *)(unaff_EBP + 8);
  *(undefined4 *)(unaff_EBP + -0x44) = *(undefined4 *)(unaff_EBP + 0x10);
  *(int *)(unaff_EBP + -0x40) = extraout_ECX + 0x53c;
  FUN_00867bc3();
  *(undefined4 *)(unaff_EBP + -4) = 0;
  *(undefined4 *)(unaff_EBP + -0x20) = 0;
  *(undefined4 *)(unaff_EBP + -0x1c) = 0;
  *(undefined4 *)(unaff_EBP + -0x18) = 0;
  *(undefined4 *)(unaff_EBP + -0x14) = 0;
  uVar3 = Ordinal_11(uVar3);
  *(undefined4 *)(unaff_EBP + -0x1c) = uVar3;
  *(undefined2 *)(unaff_EBP + -0x20) = 2;
  uVar2 = Ordinal_9(*(undefined4 *)(unaff_EBP + 0xc));
  *(undefined2 *)(unaff_EBP + -0x1e) = uVar2;
  puVar5 = (undefined4 *)(unaff_EBP + -0x3c);
  for (iVar4 = 7; iVar4 != 0; iVar4 = iVar4 + -1) {
    *puVar5 = 0;
    puVar5 = puVar5 + 1;
  }
  *(undefined4 *)(unaff_EBP + -0x24) = 0;
  *(undefined4 *)(unaff_EBP + -0x28) = 0;
  *(undefined4 *)(unaff_EBP + -0x3c) = *(undefined4 *)(unaff_EBP + -0x20);
  *(undefined4 *)(unaff_EBP + -0x38) = *(undefined4 *)(unaff_EBP + -0x1c);
  *(undefined4 *)(unaff_EBP + -0x34) = *(undefined4 *)(unaff_EBP + -0x18);
  *(undefined4 *)(unaff_EBP + -0x30) = *(undefined4 *)(unaff_EBP + -0x14);
  piVar1 = *(int **)(extraout_ECX + 0x45c);
  *(undefined1 *)(unaff_EBP + -0x2c) = 0x10;
  (**(code **)(*piVar1 + 0x18))(unaff_EBP + -0x3c);
  (**(code **)(**(int **)(extraout_ECX + 0x45c) + 8))
            (*(undefined4 *)(unaff_EBP + -0x44),*(undefined4 *)(unaff_EBP + 0x14));
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  FUN_00867bcc();
  FUN_008ae013();
  return;
}


