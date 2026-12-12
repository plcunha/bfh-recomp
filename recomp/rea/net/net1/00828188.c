// 00828188 FUN_00828188 [[00828188, 008282cd]]

undefined4 __thiscall FUN_00828188(int param_1,undefined4 param_2,int param_3)

{
  int *piVar1;
  char cVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  undefined4 uStack_10;
  undefined4 uStack_c;
  int iStack_8;
  
  iVar3 = FUN_00829860(param_2);
  if (iVar3 != 0) {
    *(int *)(iVar3 + 0x60) = *(int *)(iVar3 + 0x60) + 1;
    FUN_0084931f(&uStack_10,&uStack_c);
    iVar4 = iStack_8 - *(int *)(iVar3 + 0x4c);
    if ((iVar4 != 0) && (((byte)iVar4 & 0x3f) < 0x20)) {
      cVar2 = FUN_00848c05(uStack_10,uStack_c);
      if (cVar2 == '\0') {
        FUN_00827daf(param_2,0xd);
      }
      cVar2 = FUN_00826e0e();
      if (cVar2 != '\0') {
        *(undefined4 *)(param_1 + 0x440) = 0;
        uVar5 = iStack_8 - *(int *)(iVar3 + 0x4c) & 0x3f;
        if (1 < uVar5) {
          *(int *)(iVar3 + 0x70) = *(int *)(iVar3 + 0x70) + (uVar5 - 1);
          *(int *)(iVar3 + 0xe8) = *(int *)(iVar3 + 0xe8) << ((char)uVar5 - 1U & 0x1f);
        }
        *(int *)(iVar3 + 0xe8) = *(int *)(iVar3 + 0xe8) << 1;
        *(int *)(iVar3 + 0x70) = *(int *)(iVar3 + 0x70) + 1;
        *(int *)(iVar3 + 0x4c) = iStack_8;
        FUN_00827daf(param_2,0xe);
        return 0xe;
      }
      piVar1 = (int *)(param_1 + 0x440);
      *piVar1 = param_3;
      iVar4 = *(int *)(param_1 + 0x470);
      if (*(int *)(iVar4 + 0x38) == 1) {
        uVar5 = *(uint *)(iVar4 + 0x10);
      }
      else {
        uVar5 = *(uint *)(iVar4 + 0x14);
      }
      *(uint *)(param_1 + 0x444) = uVar5 >> 3;
      *(int *)(param_1 + 0x448) = iStack_8;
      uVar5 = iStack_8 - *(int *)(iVar3 + 0x4c) & 0x3f;
      if (1 < uVar5) {
        *(int *)(iVar3 + 0x70) = *(int *)(iVar3 + 0x70) + (uVar5 - 1);
        *(int *)(iVar3 + 0xe8) = *(int *)(iVar3 + 0xe8) << ((char)uVar5 - 1U & 0x1f);
      }
      FUN_00826ea7(1,1);
      *(int *)(iVar3 + 100) = *(int *)(iVar3 + 100) + 1;
      *(int *)(iVar3 + 0x4c) = iStack_8;
      *(int *)(iVar3 + 0x6c) = *(int *)(iVar3 + 0x6c) + param_3;
      *(undefined4 *)(param_1 + 0x44c) = 0;
      FUN_0084845f(piVar1);
      *piVar1 = 0;
      return 0;
    }
  }
  *(undefined4 *)(param_1 + 0x440) = 0;
  return 0xb;
}


