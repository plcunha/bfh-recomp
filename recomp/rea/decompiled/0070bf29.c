// 0070bf29 FUN_0070bf29 [[0070bf29, 0070c797]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0070bf29(void)

{
  float fVar1;
  char cVar2;
  undefined4 uVar3;
  int *piVar4;
  int *piVar5;
  int iVar6;
  int iVar7;
  int extraout_ECX;
  undefined4 *unaff_EBP;
  float10 fVar8;
  undefined4 uStack_2c;
  float fStack_28;
  int *piStack_24;
  
  FUN_008adf27();
  *(undefined4 *)(extraout_ECX + 100) = 0;
  if (*(char *)(*(int *)(extraout_ECX + 0x58) + 0x78) != '\0') {
    FUN_0070be8c();
  }
  if (0.0 < *(float *)(*(int *)(extraout_ECX + 0x58) + 0x70)) {
    *(undefined4 *)(extraout_ECX + 0x5c) = *(undefined4 *)(*(int *)(extraout_ECX + 0x58) + 0x70);
  }
  uVar3 = FUN_0070bbab();
  fVar1 = *(float *)(extraout_ECX + 100);
  unaff_EBP[4] = uVar3;
  if (((0.0 < fVar1) && (0.0 < *(float *)(extraout_ECX + 0x60))) && (unaff_EBP[4] == 0)) {
    fVar8 = (float10)FUN_00864982();
    unaff_EBP[1] = (float)(fVar8 - (float10)*(float *)(extraout_ECX + 100));
    if (*(float *)(extraout_ECX + 0x5c) <= (float)unaff_EBP[1]) {
      fVar1 = 0.0;
    }
    else {
      fVar1 = *(float *)(extraout_ECX + 0x60) - (float)unaff_EBP[1];
    }
    *(float *)(extraout_ECX + 0x5c) = fVar1;
  }
  piVar4 = (int *)(**(code **)(*(int *)(*(int *)(extraout_ECX + -4) + 0x1c4) + 0x84))();
  piVar5 = _DAT_0116f628;
  *unaff_EBP = piVar4;
  if (((piVar5 != (int *)0x0) && (cVar2 = (**(code **)(*piVar5 + 0x158))(), cVar2 != '\0')) &&
     ((piVar4 != (int *)0x0 && (*(int *)(extraout_ECX + -8) != 0)))) {
    piStack_24 = (int *)0x70c006;
    FUN_00501114();
    unaff_EBP[-1] = 0;
    piStack_24 = (int *)0x44;
    fStack_28 = 1.0354477e-38;
    FUN_0048fa83();
    fStack_28 = 1.0354487e-38;
    FUN_004909c4();
    unaff_EBP[-1] = 0xffffffff;
    FUN_0047f4ac();
  }
  piVar5 = *(int **)(*(int *)(extraout_ECX + -8) + 0x70);
  if (((piVar4 != (int *)0x0) && (unaff_EBP[4] != 0)) && (piVar5 != (int *)0x0)) {
    (**(code **)(*piVar5 + 0x40))();
    piStack_24 = (int *)0x70c055;
    FUN_006afca5();
    unaff_EBP[-1] = 1;
    if ((0.0 < (float)unaff_EBP[-0x53]) && (0 < (int)unaff_EBP[-0x52])) {
      piStack_24 = (int *)unaff_EBP[-0x53];
      fStack_28 = 1.035465e-38;
      (**(code **)(*piVar4 + 0x4e0))();
    }
    (**(code **)(*piVar4 + 0xc4))();
    piVar5 = (int *)thunk_FUN_004f854d();
    if (piVar5 != (int *)0x0) {
      piVar4 = (int *)*unaff_EBP;
      iVar6 = *piVar4;
      unaff_EBP[4] = 0x100000;
      (**(code **)(iVar6 + 0x1d0))();
      uVar3 = FUN_006e24e6();
      unaff_EBP[1] = uVar3;
      fVar8 = (float10)FUN_0048f7f6();
      unaff_EBP[2] = (float)fVar8;
      fVar8 = (float10)_CIsqrt();
      unaff_EBP[2] = (float)fVar8;
      if (_DAT_00d259c4 < (float)unaff_EBP[2]) {
        piStack_24 = (int *)0x70c0f3;
        iVar6 = FUN_0040329c();
        unaff_EBP[2] = iVar6;
        *(undefined1 *)(unaff_EBP + -1) = 2;
        if (iVar6 != 0) {
          unaff_EBP[3] = &uStack_2c;
          FUN_0044e15a(unaff_EBP + -0x18);
          FUN_007a2ce7(unaff_EBP[-0x1c],unaff_EBP[-0x1d]);
        }
        iVar6 = *piVar5;
        *(undefined1 *)(unaff_EBP + -1) = 1;
        piStack_24 = (int *)0x70c13a;
        (**(code **)(iVar6 + 0x40))();
      }
      fVar8 = (float10)FUN_0048f7f6();
      unaff_EBP[2] = (float)fVar8;
      fVar8 = (float10)_CIsqrt();
      unaff_EBP[2] = (float)fVar8;
      if (_DAT_00d259c4 < (float)unaff_EBP[2]) {
        piStack_24 = (int *)0x70c167;
        iVar6 = FUN_0040329c();
        unaff_EBP[2] = iVar6;
        *(undefined1 *)(unaff_EBP + -1) = 3;
        if (iVar6 != 0) {
          unaff_EBP[3] = &uStack_2c;
          FUN_0044e15a(unaff_EBP + -0x15);
          FUN_007a2d7d(unaff_EBP[-0x1c],unaff_EBP[-0x1d]);
        }
        iVar6 = *piVar5;
        *(undefined1 *)(unaff_EBP + -1) = 1;
        piStack_24 = (int *)0x70c1ae;
        (**(code **)(iVar6 + 0x40))();
      }
      if (0.0 < (float)unaff_EBP[-0x4f]) {
        piStack_24 = (int *)0x70c1c4;
        iVar6 = FUN_0040329c();
        unaff_EBP[3] = iVar6;
        *(undefined1 *)(unaff_EBP + -1) = 4;
        if (iVar6 != 0) {
          fStack_28 = (float)unaff_EBP[-0x4f];
          piStack_24 = *(int **)(extraout_ECX + -4);
          uStack_2c = 0x70c1e5;
          FUN_007a2998();
        }
        iVar6 = *piVar5;
        *(undefined1 *)(unaff_EBP + -1) = 1;
        piStack_24 = (int *)0x70c1f5;
        (**(code **)(iVar6 + 0x40))();
        unaff_EBP[4] = 0x20000;
      }
      if (0.0 < (float)unaff_EBP[-0x4e]) {
        piStack_24 = (int *)0x70c212;
        iVar6 = FUN_0040329c();
        unaff_EBP[3] = iVar6;
        *(undefined1 *)(unaff_EBP + -1) = 5;
        if (iVar6 != 0) {
          uStack_2c = unaff_EBP[-0x4e];
          fStack_28 = *(float *)(extraout_ECX + -4);
          piStack_24 = piVar4;
          FUN_007a2881(unaff_EBP[-0x47],unaff_EBP[-0x48]);
        }
        iVar6 = *piVar5;
        *(undefined1 *)(unaff_EBP + -1) = 1;
        piStack_24 = (int *)0x70c25b;
        (**(code **)(iVar6 + 0x40))();
        unaff_EBP[4] = 4;
      }
      if (0.0 < (float)unaff_EBP[-0x4d]) {
        piStack_24 = (int *)0x70c278;
        iVar6 = FUN_0040329c();
        unaff_EBP[3] = iVar6;
        *(undefined1 *)(unaff_EBP + -1) = 6;
        if (iVar6 != 0) {
          uStack_2c = unaff_EBP[-0x4d];
          fStack_28 = *(float *)(extraout_ECX + -4);
          piStack_24 = piVar4;
          FUN_007a28bf(unaff_EBP[-0x47],unaff_EBP[-0x48]);
        }
        iVar6 = *piVar5;
        *(undefined1 *)(unaff_EBP + -1) = 1;
        piStack_24 = (int *)0x70c2c1;
        (**(code **)(iVar6 + 0x40))();
        unaff_EBP[4] = 8;
      }
      if ((uint)unaff_EBP[1] < 3) {
        iVar6 = unaff_EBP[1];
        if (0.0 < (float)unaff_EBP[iVar6 + -0xe]) {
          piStack_24 = (int *)0x70c2eb;
          iVar7 = FUN_0040329c();
          unaff_EBP[3] = iVar7;
          *(undefined1 *)(unaff_EBP + -1) = 7;
          if (iVar7 != 0) {
            fStack_28 = (float)unaff_EBP[iVar6 + -0xe];
            piStack_24 = *(int **)(extraout_ECX + -4);
            uStack_2c = 0x70c30a;
            FUN_007a2a17();
          }
          iVar6 = *piVar5;
          *(undefined1 *)(unaff_EBP + -1) = 1;
          piStack_24 = (int *)0x70c31a;
          (**(code **)(iVar6 + 0x40))();
          unaff_EBP[4] = 0x40000;
        }
        if (((uint)unaff_EBP[1] < 3) && (0.0 < (float)unaff_EBP[-0xb])) {
          piStack_24 = (int *)0x70c33a;
          iVar6 = FUN_0040329c();
          unaff_EBP[3] = iVar6;
          *(undefined1 *)(unaff_EBP + -1) = 8;
          if (iVar6 != 0) {
            fStack_28 = (float)unaff_EBP[-4];
            piStack_24 = *(int **)(extraout_ECX + -4);
            uStack_2c = unaff_EBP[-5];
            FUN_007a2a57(unaff_EBP[-0xb],unaff_EBP[-10],unaff_EBP[-9],unaff_EBP[-8],unaff_EBP[-7],
                         unaff_EBP[-6]);
          }
          iVar6 = *piVar5;
          *(undefined1 *)(unaff_EBP + -1) = 1;
          piStack_24 = (int *)0x70c39d;
          (**(code **)(iVar6 + 0x40))();
          unaff_EBP[4] = 0x80000;
        }
      }
      if ((0.0 < (float)unaff_EBP[-0x47]) && (0.0 < (float)unaff_EBP[-0x45])) {
        piStack_24 = (int *)0x70c3cf;
        iVar6 = FUN_0040329c();
        unaff_EBP[3] = iVar6;
        *(undefined1 *)(unaff_EBP + -1) = 9;
        if (iVar6 != 0) {
          uStack_2c = unaff_EBP[-0xf];
          piStack_24 = *(int **)(extraout_ECX + -4);
          fStack_28 = (float)unaff_EBP[-0x12];
          FUN_007a28f7(unaff_EBP[-0x47],_DAT_00d2b170,unaff_EBP[-0x45],unaff_EBP[-0x44],
                       unaff_EBP[-0x43],unaff_EBP[-0x42]);
        }
        iVar6 = *piVar5;
        *(undefined1 *)(unaff_EBP + -1) = 1;
        piStack_24 = (int *)0x70c440;
        (**(code **)(iVar6 + 0x40))();
        unaff_EBP[4] = 0x200;
      }
      if ((0.0 < (float)unaff_EBP[-0x40]) && (0.0 < (float)unaff_EBP[-0x47])) {
        piStack_24 = (int *)0x70c46e;
        iVar6 = FUN_0040329c();
        unaff_EBP[3] = iVar6;
        *(undefined1 *)(unaff_EBP + -1) = 10;
        if (iVar6 != 0) {
          fStack_28 = (float)unaff_EBP[-0x3f];
          piStack_24 = *(int **)(extraout_ECX + -4);
          uStack_2c = unaff_EBP[-0x40];
          FUN_007a294b(unaff_EBP[-0x47],_DAT_00d2b170);
        }
        iVar6 = *piVar5;
        *(undefined1 *)(unaff_EBP + -1) = 1;
        piStack_24 = (int *)0x70c4c1;
        (**(code **)(iVar6 + 0x40))();
        unaff_EBP[4] = 0x40;
      }
      if ((0.0 < (float)unaff_EBP[-0x3e]) && (0.0 < (float)unaff_EBP[-0x3d])) {
        piStack_24 = (int *)0x70c4f3;
        iVar6 = FUN_0040329c();
        unaff_EBP[3] = iVar6;
        *(undefined1 *)(unaff_EBP + -1) = 0xb;
        if (iVar6 != 0) {
          uStack_2c = unaff_EBP[-0xf];
          piStack_24 = *(int **)(extraout_ECX + -4);
          fStack_28 = (float)unaff_EBP[-0x12];
          FUN_007a29c9(unaff_EBP[-0x47],_DAT_00d2b170,unaff_EBP[-0x3e],unaff_EBP[-0x3d],
                       unaff_EBP[-0x3c]);
        }
        iVar6 = *piVar5;
        *(undefined1 *)(unaff_EBP + -1) = 1;
        piStack_24 = (int *)0x70c55a;
        (**(code **)(iVar6 + 0x40))();
        unaff_EBP[4] = 0x10;
      }
      if (0.0 < (float)unaff_EBP[-0x3b]) {
        piStack_24 = (int *)0x70c57f;
        iVar6 = FUN_0040329c();
        unaff_EBP[3] = iVar6;
        *(undefined1 *)(unaff_EBP + -1) = 0xc;
        if (iVar6 != 0) {
          uStack_2c = unaff_EBP[-0xf];
          piStack_24 = *(int **)(extraout_ECX + -4);
          fStack_28 = (float)unaff_EBP[-0x12];
          FUN_007a2b89(unaff_EBP[-0x47],_DAT_00d2b170,unaff_EBP[-0x3b],unaff_EBP[-0x3a],
                       unaff_EBP[-0x39],unaff_EBP[-0x38],unaff_EBP[-0x37],unaff_EBP[-0x36]);
        }
        iVar6 = *piVar5;
        *(undefined1 *)(unaff_EBP + -1) = 1;
        piStack_24 = (int *)0x70c600;
        (**(code **)(iVar6 + 0x40))();
        unaff_EBP[4] = 2;
      }
      if (((uint)unaff_EBP[1] < 3) && ((float)unaff_EBP[unaff_EBP[1] - 0x4c] != 1.0)) {
        piStack_24 = (int *)0x70c626;
        iVar6 = FUN_0040329c();
        unaff_EBP[3] = iVar6;
        *(undefined1 *)(unaff_EBP + -1) = 0xd;
        if (iVar6 != 0) {
          uStack_2c = unaff_EBP[-0xf];
          piStack_24 = *(int **)(extraout_ECX + -4);
          fStack_28 = (float)unaff_EBP[-0x12];
          FUN_007a2287(unaff_EBP[-0x47],unaff_EBP[-0x48],unaff_EBP + -0x4c,unaff_EBP[-0x49]);
        }
        iVar6 = *piVar5;
        *(undefined1 *)(unaff_EBP + -1) = 1;
        piStack_24 = (int *)0x70c680;
        (**(code **)(iVar6 + 0x40))();
        unaff_EBP[4] = 0x100;
      }
      if ((float)unaff_EBP[-0x54] <= 0.0) {
        if ((float)unaff_EBP[-0x5e] == 0.0) {
          if ((float)unaff_EBP[-0x60] <= 0.0) {
            if (((2 < (uint)unaff_EBP[1]) || ((float)unaff_EBP[-0x45] <= 0.0)) ||
               ((float)unaff_EBP[unaff_EBP[1] - 0x4c] <= 1.0)) {
              if (0.0 < (float)unaff_EBP[-0x5c]) {
                unaff_EBP[4] = 0x4000;
              }
            }
            else {
              unaff_EBP[4] = 0x80;
            }
          }
          else {
            unaff_EBP[4] = 0x20;
          }
        }
        else {
          unaff_EBP[4] = 0x800;
        }
      }
      else {
        unaff_EBP[4] = 1;
      }
      if ((unaff_EBP[-0x11] != 0x1b) && (cVar2 = FUN_007a19c2(), cVar2 != '\0')) {
        piStack_24 = (int *)0x70c731;
        iVar6 = FUN_0040329c();
        unaff_EBP[3] = iVar6;
        *(undefined1 *)(unaff_EBP + -1) = 0xe;
        if (iVar6 != 0) {
          piStack_24 = (int *)unaff_EBP[4];
          fStack_28 = (float)unaff_EBP[-0x11];
          uStack_2c = _DAT_00d2b170;
          FUN_007a221c(unaff_EBP[-0x10]);
        }
        iVar6 = *piVar5;
        *(undefined1 *)(unaff_EBP + -1) = 1;
        piStack_24 = (int *)0x70c76f;
        (**(code **)(iVar6 + 0x40))();
      }
    }
    unaff_EBP[-1] = 0xffffffff;
    FUN_006afc73();
  }
  FUN_0072c42e();
  ExceptionList = (void *)unaff_EBP[-3];
  return;
}


