// 0065ab0c FUN_0065ab0c [[0065ab0c, 0065ae0e]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall
FUN_0065ab0c(int *param_1,int param_2,float *param_3,undefined4 param_4,byte param_5)

{
  float fVar1;
  char cVar2;
  int *piVar3;
  int *piVar4;
  int iVar5;
  undefined4 uVar6;
  int iVar7;
  float *pfVar8;
  float10 fVar9;
  float10 fVar10;
  float10 fVar11;
  
  if ((param_2 == 0) || (param_1[0x85] != param_2)) {
    piVar3 = (int *)thunk_FUN_004f8524();
    if (piVar3 != (int *)0x0) {
      iVar7 = (**(code **)(*piVar3 + 0x188))();
      piVar4 = (int *)(**(code **)(**(int **)(iVar7 + 0x24) + 0x5c))(_DAT_00d3a8c8);
      if (((piVar4 != (int *)0x0) && (cVar2 = (**(code **)(*piVar4 + 0x1c4))(), cVar2 != '\0')) &&
         (iVar7 = (**(code **)(*piVar3 + 0x174))(), iVar7 != 0)) {
        iVar7 = (**(code **)(*piVar4 + 0x1dc))();
        iVar5 = (**(code **)(*piVar3 + 0x174))();
        fVar1 = (float)iVar5;
        if (iVar5 < 0) {
          fVar1 = fVar1 + _DAT_00d26090;
        }
        fVar1 = 1.0 - fVar1 * (1.0 / (float)iVar7);
        cVar2 = FUN_005014d3(3);
        if (cVar2 != '\0') {
          fVar9 = (float10)FUN_005182d1(3);
          param_3[3] = (float)(fVar9 * (float10)fVar1);
        }
        cVar2 = FUN_005014d3(0);
        if (cVar2 != '\0') {
          fVar9 = (float10)FUN_005182d1(0);
          *param_3 = (float)(fVar9 * (float10)fVar1);
        }
        cVar2 = FUN_005014d3(1);
        if (cVar2 != '\0') {
          fVar9 = (float10)FUN_005182d1(1);
          param_3[1] = (float)(fVar9 * (float10)fVar1);
        }
        cVar2 = FUN_005014d3(2);
        if (cVar2 != '\0') {
          fVar9 = (float10)FUN_005182d1(2);
          param_3[2] = (float)(fVar9 * (float10)fVar1);
        }
        cVar2 = FUN_005014d3(4);
        if (cVar2 != '\0') {
          fVar9 = (float10)FUN_005182d1(4);
          param_3[4] = (float)(fVar9 * (float10)fVar1);
        }
        cVar2 = FUN_005014d3(5);
        if (cVar2 != '\0') {
          fVar9 = (float10)FUN_005182d1(5);
          param_3[5] = (float)(fVar9 * (float10)fVar1);
        }
      }
    }
    piVar3 = (int *)FUN_00465d6f();
    param_3 = (float *)0x0;
    if (piVar3 != (int *)0x0) {
      param_3 = (float *)(**(code **)(*piVar3 + 0xc))(_DAT_00e9958c);
    }
    piVar3 = (int *)param_1[9];
    uVar6 = FUN_0074e89f();
    fVar9 = (float10)FUN_005182d1(uVar6);
    uVar6 = FUN_0074e8a6();
    fVar10 = (float10)FUN_005182d1(uVar6);
    uVar6 = FUN_0074e8ad();
    fVar11 = (float10)FUN_005182d1(uVar6);
    pfVar8 = (float *)(param_1 + 0x6c);
    *pfVar8 = (float)fVar9;
    param_1[0x6d] = (int)(float)fVar10;
    param_1[0x6e] = (int)(float)fVar11;
    FUN_0044e15a(piVar3 + 200);
    fVar10 = (float10)FUN_0048f7f6();
    fVar9 = (float10)0;
    if (fVar9 < fVar10) {
      if ((param_3 == (float *)0x0) || (*(int *)((int)param_3 + 0x34) != 0)) {
        param_1[0x87] = (int)(float)fVar9;
        param_1[0x88] = (int)(float)fVar9;
        param_1[0x89] = (int)(float)fVar9;
      }
      else {
        FUN_0065a46b(param_1 + 0x87,param_4);
      }
      if (((param_3 != (float *)0x0) && (*(int *)((int)param_3 + 0x34) == 0)) ||
         ((param_5 & 4) == 0)) {
        param_3 = (float *)0x3;
        do {
          if (*pfVar8 == 0.0) {
LAB_0065adb9:
            *pfVar8 = pfVar8[0x1b];
          }
          else {
            fVar9 = (float10)FUN_0065b179(*pfVar8);
            fVar10 = (float10)FUN_0065b179(pfVar8[0x1b]);
            if (((float10)(float)fVar9 == fVar10) && (ABS(*pfVar8) < ABS(pfVar8[0x1b])))
            goto LAB_0065adb9;
          }
          pfVar8 = pfVar8 + 1;
          param_3 = (float *)((int)param_3 + -1);
        } while (param_3 != (float *)0x0);
      }
    }
    if ((((param_1[5] & 0x800U) == 0) &&
        (iVar7 = (**(code **)(*piVar3 + 0x10))(), iVar7 != _DAT_00e995fc)) &&
       (iVar7 = (**(code **)(*piVar3 + 0x10))(), iVar7 != _DAT_00e9960c)) {
      (**(code **)(*param_1 + 0x54))(0x800,0);
      param_1[0x84] = _DAT_00dca910;
    }
  }
  else {
    for (iVar7 = 0x40; iVar7 != 0; iVar7 = iVar7 + -1) {
      *param_3 = 0.0;
      param_3 = param_3 + 1;
    }
    param_1[0x6c] = 0;
    param_1[0x6d] = 0;
    param_1[0x6e] = 0;
  }
  return;
}


