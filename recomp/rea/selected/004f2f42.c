// 004f2f42 FUN_004f2f42 [[004f2f42, 004f3072]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 FUN_004f2f42(void)

{
  short sVar1;
  short sVar2;
  int *piVar3;
  float10 fVar4;
  int iVar5;
  int *piVar6;
  int iVar7;
  int *piVar8;
  int iVar9;
  float10 fVar10;
  
  iVar5 = DAT_011dc64c;
  fVar10 = (float10)FUN_00864982();
  fVar4 = (float10)_DAT_00d2b180;
  sVar1 = 0;
  sVar2 = 0;
  piVar6 = (int *)(**(code **)(*DAT_011fd0b4 + 0x30))();
  if (piVar6 != (int *)0x0) {
    iVar7 = (**(code **)(*piVar6 + 0x54))();
    if (iVar7 != 0) {
      piVar8 = (int *)(**(code **)(*piVar6 + 0x54))();
      iVar7 = (**(code **)(*piVar8 + 0xd0))();
      if (iVar7 != 0) {
        piVar8 = (int *)(**(code **)(*piVar6 + 0x54))();
        iVar7 = (**(code **)(*piVar8 + 0xd0))();
        sVar1 = *(short *)(iVar7 + 4);
      }
    }
    iVar7 = (**(code **)(*piVar6 + 0xc4))();
    if (iVar7 != 0) {
      piVar8 = (int *)(**(code **)(*piVar6 + 0xc4))();
      iVar7 = (**(code **)(*piVar8 + 0xd0))();
      if (iVar7 != 0) {
        piVar6 = (int *)(**(code **)(*piVar6 + 0xc4))();
        iVar7 = (**(code **)(*piVar6 + 0xd0))();
        sVar2 = *(short *)(iVar7 + 4);
      }
    }
  }
  piVar6 = *(int **)(iVar5 + 0x48);
  piVar8 = (int *)*piVar6;
  while (piVar8 != piVar6) {
    iVar7 = piVar8[4];
    iVar9 = *(int *)(iVar7 + 0x10);
    if ((((*(char *)(**(int **)(iVar9 + 4) + 0xc) != '\0') && (sVar1 != *(short *)(iVar7 + 4))) &&
        (sVar2 != *(short *)(iVar7 + 4))) && (iVar9 != *(int *)(iVar7 + 0x14))) {
      do {
        for (piVar6 = *(int **)(iVar9 + 4); piVar6 != *(int **)(iVar9 + 8); piVar6 = piVar6 + 1) {
          piVar3 = *(int **)(*piVar6 + 0x18);
          if (piVar3 != (int *)0x0) {
            *(undefined1 *)(piVar3 + 3) = 0;
            (**(code **)(*piVar3 + 0x14))((float)(fVar10 * fVar4));
          }
        }
        iVar9 = iVar9 + 0x10;
      } while (iVar9 != *(int *)(iVar7 + 0x14));
    }
    FUN_004f4c7a();
    piVar6 = *(int **)(iVar5 + 0x48);
  }
  return CONCAT31((int3)((uint)piVar8 >> 8),1);
}


