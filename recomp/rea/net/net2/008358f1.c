// 008358f1 FUN_008358f1 [[008358f1, 00835981]]

void FUN_008358f1(void)

{
  char cVar1;
  int iVar2;
  undefined4 uVar3;
  int iVar4;
  int unaff_EBP;
  undefined4 *puVar5;
  
  FUN_008adf90(0x24);
  iVar4 = *(int *)(unaff_EBP + 8);
  iVar2 = FUN_0040329c(100);
  *(int *)(unaff_EBP + -0x30) = iVar2;
  *(undefined4 *)(unaff_EBP + -4) = 0;
  if (iVar2 == 0) {
    *(undefined4 *)(unaff_EBP + -0x30) = 0;
  }
  else {
    uVar3 = FUN_00831423();
    *(undefined4 *)(unaff_EBP + -0x30) = uVar3;
  }
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  puVar5 = (undefined4 *)(unaff_EBP + -0x2c);
  for (iVar2 = 7; iVar2 != 0; iVar2 = iVar2 + -1) {
    *puVar5 = 0;
    puVar5 = puVar5 + 1;
  }
  *(undefined1 *)(unaff_EBP + -0x1c) = 0x10;
  *(undefined4 *)(unaff_EBP + -0x14) = 0;
  *(undefined4 *)(unaff_EBP + -0x18) = 0;
  if ((*(int *)(iVar4 + 0x14) == 0) || (iVar4 = FUN_00831948(0), iVar4 != 0)) {
    cVar1 = '\0';
  }
  else {
    cVar1 = func_0x0083192d(unaff_EBP + -0x2c,*(undefined4 *)(unaff_EBP + 0xc));
  }
  if ((cVar1 == '\0') && (*(undefined4 **)(unaff_EBP + -0x30) != (undefined4 *)0x0)) {
    (**(code **)**(undefined4 **)(unaff_EBP + -0x30))(1);
  }
  FUN_008ae013();
  return;
}


