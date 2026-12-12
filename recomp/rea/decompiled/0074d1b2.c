// 0074d1b2 FUN_0074d1b2 [[0074d1b2, 0074d4b8]]

/* WARNING: Type propagation algorithm not settling */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __thiscall
FUN_0074d1b2(int param_1,int param_2,undefined4 param_3,char param_4,char param_5)

{
  bool bVar1;
  char cVar2;
  int iVar3;
  int *piVar4;
  int iVar5;
  float *pfVar6;
  undefined4 uVar7;
  int *piVar8;
  int *piVar9;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  if ((*(int *)(param_1 + 8) == param_2) && (param_4 == '\0')) {
    return 1;
  }
  iVar5 = *(int *)(param_1 + -0x234);
  bVar1 = true;
  iVar3 = (**(code **)(*_DAT_011fd0b4 + 0x30))();
  if (iVar3 != 0) {
    piVar4 = (int *)(**(code **)(*_DAT_011fd0b4 + 0x30))();
    cVar2 = (**(code **)(*piVar4 + 0x7c))();
    if ((cVar2 != '\0') && (*(char *)(_DAT_01194de4 + 0x91) == '\0')) {
      bVar1 = false;
    }
  }
  switch(param_2) {
  case 0:
    param_2 = 1;
  case 1:
    cVar2 = *(char *)(iVar5 + 0x37c);
    break;
  case 2:
    if (*(char *)(iVar5 + 0x382) == '\0') {
      return 0;
    }
    cVar2 = *(char *)(_DAT_01194de4 + 0x8d);
    break;
  case 3:
    cVar2 = *(char *)(iVar5 + 0x37d);
    goto LAB_0074d22b;
  case 4:
    cVar2 = *(char *)(iVar5 + 0x381);
LAB_0074d22b:
    if (cVar2 == '\0') {
      return 0;
    }
    if (!bVar1) {
      return 0;
    }
    FUN_00747f84();
    goto LAB_0074d3b0;
  case 5:
    if (*(char *)(iVar5 + 0x37e) == '\0') {
      return 0;
    }
    if (!bVar1) {
      return 0;
    }
    goto LAB_0074d26b;
  case 6:
    if (*(char *)(iVar5 + 0x37f) == '\0') {
      return 0;
    }
    iVar5 = (**(code **)(**(int **)(param_1 + -0x224) + 0x78))();
    fStack_8 = (float)_DAT_00dee5a8;
    fStack_10 = *(float *)(iVar5 + 0x20) * fStack_8;
    fStack_c = *(float *)(iVar5 + 0x24) * fStack_8;
    fStack_8 = fStack_8 * *(float *)(iVar5 + 0x28);
    pfVar6 = (float *)(**(code **)(*(int *)(param_1 + -600) + 0x60))();
    fStack_1c = fStack_10 + *pfVar6;
    fStack_18 = pfVar6[1] + fStack_c;
    fStack_14 = pfVar6[2] + fStack_8;
    FUN_004128d2(&fStack_1c);
    uVar7 = (**(code **)(*(int *)(param_1 + -600) + 0x60))();
    FUN_004128d2(uVar7);
LAB_0074d26b:
    FUN_0074dd92();
    goto LAB_0074d3b0;
  case 7:
    return 0;
  case 8:
    if (*(char *)(iVar5 + 0x380) == '\0') {
      return 0;
    }
    fStack_1c = 0.0;
    fStack_18 = 0.0;
    fStack_14 = 0.0;
    cVar2 = FUN_00591e21(&fStack_1c);
    if (cVar2 != '\0') {
      return 0;
    }
    fStack_8 = (float)_DAT_00dee5a8;
    fStack_10 = *(float *)(param_1 + 0xb0) * fStack_8;
    fStack_c = *(float *)(param_1 + 0xb4) * fStack_8;
    fStack_8 = fStack_8 * *(float *)(param_1 + 0xb8);
    fStack_1c = *(float *)(param_1 + 0xc0) + fStack_10;
    fStack_18 = *(float *)(param_1 + 0xc4) + fStack_c;
    fStack_14 = *(float *)(param_1 + 200) + fStack_8;
    FUN_004128d2(&fStack_1c);
    goto LAB_0074d3b0;
  default:
    goto LAB_0074d4b4;
  }
  if (cVar2 == '\0') {
LAB_0074d4b4:
    return 0;
  }
LAB_0074d3b0:
  FUN_0074cf5a(param_2,0xffffffff);
  *(undefined4 *)(param_1 + 0xd0) = *(undefined4 *)(param_1 + 8);
  *(int *)(param_1 + 8) = param_2;
  uVar7 = (**(code **)(*(int *)(param_1 + -600) + 0x78))();
  FUN_0084f61f(uVar7);
  piVar4 = (int *)FUN_00465d6f();
  if (piVar4 == (int *)0x0) {
    piVar8 = (int *)FUN_0091cb47();
    piVar8 = (int *)(**(code **)(*piVar8 + 0xc))(_DAT_00e997fc);
    if (piVar8 != (int *)0x0) {
      piVar8 = (int *)(**(code **)(*piVar8 + 0x54))();
      goto LAB_0074d419;
    }
  }
  else {
    piVar8 = (int *)(**(code **)(*piVar4 + 0x10))();
LAB_0074d419:
    if ((piVar8 != (int *)0x0) && (param_5 != '\0')) {
      (**(code **)(*piVar8 + 0xac))(0,0,9);
    }
    if (piVar4 != (int *)0x0) {
      piVar4 = (int *)(**(code **)(*piVar4 + 0xc))(_DAT_00e9958c);
      goto LAB_0074d451;
    }
  }
  piVar4 = (int *)0x0;
LAB_0074d451:
  piVar8 = (int *)(**(code **)(*_DAT_011fd0b4 + 0x30))();
  if (((piVar4 != (int *)0x0) && (piVar8 != (int *)0x0)) &&
     ((piVar9 = (int *)(**(code **)(*piVar8 + 0x54))(), piVar4 == piVar9 ||
      (piVar9 = (int *)(**(code **)(*piVar8 + 0xc4))(), piVar4 == piVar9)))) {
    if (param_5 != '\0') {
      (**(code **)(*piVar4 + 0x100))(0x1c,piVar8,0);
    }
    (**(code **)(*_DAT_011df164 + 0x14))(2,0x1f,(int *)(param_1 + -600),0);
  }
  return 1;
}


