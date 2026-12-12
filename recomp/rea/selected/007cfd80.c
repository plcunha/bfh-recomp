// 007cfd80 FUN_007cfd80 [[007cfd80, 007cff6b]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_007cfd80(void)

{
  float *pfVar1;
  float fVar2;
  float fVar3;
  int *piVar4;
  float *pfVar5;
  char cVar6;
  float *in_EAX;
  int iVar7;
  undefined4 uVar8;
  int *piVar9;
  int unaff_EBP;
  int *unaff_ESI;
  undefined4 uStack_3c;
  undefined4 uStack_38;
  float *pfStack_34;
  int iStack_30;
  int iStack_2c;
  int iStack_28;
  int iStack_24;
  int iStack_20;
  undefined4 uStack_1c;
  undefined4 uStack_18;
  undefined4 uStack_14;
  undefined4 uStack_10;
  float *pfStack_c;
  int iStack_8;
  int iStack_4;
  
  iStack_4 = 0x7cfd89;
  iVar7 = (**(code **)(*unaff_ESI + 0x3c))();
  iStack_4 = 0x7cfd91;
  iVar7 = (**(code **)(**(int **)(iVar7 + 0x4c) + 0x48))();
  pfVar1 = (float *)(iVar7 + 0x30);
  *(float *)(unaff_EBP + 0x78) = *in_EAX - *pfVar1;
  *(float *)(unaff_EBP + 0x6c) = in_EAX[1] - *(float *)(iVar7 + 0x34);
  fVar2 = in_EAX[2];
  fVar3 = *(float *)(iVar7 + 0x38);
  *(undefined4 *)(unaff_EBP + -0x18) = 0;
  *(undefined4 *)(unaff_EBP + -0x14) = 0;
  *(undefined4 *)(unaff_EBP + -0x10) = 0;
  *(float *)(unaff_EBP + 0x68) = fVar2 - fVar3;
  *(undefined4 *)(unaff_EBP + 0x34) = *(undefined4 *)(unaff_EBP + 0x78);
  *(undefined4 *)(unaff_EBP + 0x38) = *(undefined4 *)(unaff_EBP + 0x6c);
  *(undefined4 *)(unaff_EBP + 0x3c) = *(undefined4 *)(unaff_EBP + 0x68);
  iVar7 = *DAT_011fd0ac;
  iStack_4 = unaff_EBP + -0x1c;
  iStack_8 = unaff_EBP + 0x34;
  *(undefined4 *)(unaff_EBP + -4) = 1;
  uStack_10 = 0x7cfde8;
  pfStack_c = pfVar1;
  (**(code **)(iVar7 + 0x138))();
  piVar9 = *(int **)(unaff_EBP + -0x18);
  *(undefined4 *)(unaff_EBP + -0x4c) = 0;
  *(undefined4 *)(unaff_EBP + -0x48) = 0;
  *(undefined4 *)(unaff_EBP + -0x44) = 0;
  *(undefined4 *)(unaff_EBP + -0x40) = 0;
  *(undefined4 *)(unaff_EBP + -0x3c) = 0;
  *(undefined4 *)(unaff_EBP + -0x38) = 0;
  do {
    *(int **)(unaff_EBP + 0x78) = piVar9;
    if (piVar9 == *(int **)(unaff_EBP + -0x14)) {
LAB_007cff4f:
      uStack_10 = 0x7cff57;
      FUN_004140da();
      ExceptionList = *(void **)(unaff_EBP + -0xc);
      return;
    }
    piVar9 = (int *)*piVar9;
    if (piVar9 != (int *)0x0) {
      uStack_10 = 2;
      uStack_14 = 0x7cfe1a;
      cVar6 = (**(code **)(*piVar9 + 0xc4))();
      if (cVar6 != '\0') {
        uStack_10 = 0x7cfe29;
        uVar8 = (**(code **)(*piVar9 + 0x60))();
        piVar4 = (int *)piVar9[0x13];
        *(undefined4 *)(unaff_EBP + 0x6c) = uVar8;
        uStack_10 = 0x7cfe34;
        iVar7 = (**(code **)(*piVar4 + 0x48))();
        pfVar5 = *(float **)(unaff_EBP + 0x6c);
        *(float *)(unaff_EBP + 0x6c) = *pfVar5 - *(float *)(iVar7 + 0x30);
        *(float *)(unaff_EBP + 0x68) = pfVar5[1] - *(float *)(iVar7 + 0x34);
        *(float *)(unaff_EBP + 100) = pfVar5[2] - *(float *)(iVar7 + 0x38);
        *(float *)(unaff_EBP + 0x6c) = *(float *)(unaff_EBP + 0x34) - *(float *)(unaff_EBP + 0x6c);
        *(float *)(unaff_EBP + 0x68) = *(float *)(unaff_EBP + 0x38) - *(float *)(unaff_EBP + 0x68);
        *(float *)(unaff_EBP + 100) = *(float *)(unaff_EBP + 0x3c) - *(float *)(unaff_EBP + 100);
        *(undefined4 *)(unaff_EBP + -0x28) = *(undefined4 *)(unaff_EBP + 0x6c);
        *(undefined4 *)(unaff_EBP + -0x24) = *(undefined4 *)(unaff_EBP + 0x68);
        *(undefined4 *)(unaff_EBP + -0x20) = *(undefined4 *)(unaff_EBP + 100);
        piVar4 = (int *)piVar9[0x12];
        *(int **)(unaff_EBP + 0x6c) = piVar4;
        *(int *)(unaff_EBP + 0x68) = *piVar4 + 0x58;
        uStack_10 = 0;
        uStack_14 = 1;
        uStack_18 = 0;
        uStack_1c = 0;
        iStack_20 = unaff_EBP + 0x58;
        iStack_24 = unaff_EBP + 0x30;
        iStack_28 = unaff_EBP + -0x40;
        iStack_2c = unaff_EBP + -0x4c;
        iStack_30 = unaff_EBP + -0x28;
        uStack_38 = 0x7cfeaf;
        pfStack_34 = pfVar1;
        uStack_38 = (**(code **)(*piVar9 + 0x7c))();
        uStack_3c = 0x7cfeb7;
        uStack_3c = (**(code **)(*piVar9 + 0x78))();
        cVar6 = (*(code *)**(undefined4 **)(unaff_EBP + 0x68))(2,1);
        if (cVar6 != '\0') {
          if (DAT_0116f628 != (int *)0x0) {
            uStack_10 = 0x7cfeef;
            piVar9 = (int *)(**(code **)(*unaff_ESI + 0x3c))();
            uStack_10 = 1;
            uStack_14 = 0;
            uStack_18 = 1;
            uStack_1c = 1;
            iStack_20 = 0;
            iStack_24 = 0x4e;
            iStack_30 = 0;
            *(int **)(unaff_EBP + 0x78) = &iStack_30;
            iStack_2c = 0x3f800000;
            iStack_28 = 0;
            iVar7 = *DAT_0116f628;
            pfStack_34 = (float *)0x7cff1f;
            uVar8 = (**(code **)(*piVar9 + 0x60))();
            *(undefined4 **)(unaff_EBP + 0x78) = &uStack_3c;
            FUN_0044e15a(uVar8);
            uVar8 = (**(code **)(*unaff_ESI + 0x3c))(_DAT_00d51258,0,0,0,0xffffffff,0,0,0);
            (**(code **)(iVar7 + 0xec))(uVar8);
          }
          goto LAB_007cff4f;
        }
      }
    }
    piVar9 = (int *)(*(int *)(unaff_EBP + 0x78) + 4);
  } while( true );
}


