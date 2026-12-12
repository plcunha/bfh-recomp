// 006e91d4 FUN_006e91d4 [[006e91d4, 006e92db]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006e91d4(int *param_1)

{
  float fVar1;
  float fVar2;
  int *piVar3;
  char cVar4;
  undefined4 uVar5;
  int iVar6;
  float10 fVar7;
  
  uVar5 = (**(code **)(param_1[-0x65] + 0x60))();
  FUN_004128d2(uVar5);
  if (param_1[0x10] == 0) {
    iVar6 = 0;
  }
  else {
    iVar6 = *(int *)(param_1[0x10] + 4);
  }
  if (iVar6 != 0) {
    cVar4 = (**(code **)(*_DAT_0116f628 + 0x158))();
    if (cVar4 != '\0') {
      iVar6 = (**(code **)(param_1[-0x65] + 0xd0))();
      if (iVar6 != 0) {
        FUN_006e6afd();
        (**(code **)(*param_1 + 0x24))();
      }
    }
  }
  FUN_006e6775();
  if (((char)param_1[0x33] != '\0') && (piVar3 = (int *)param_1[-0x52], piVar3 != (int *)0x0)) {
    uVar5 = (**(code **)(*piVar3 + 0x58))();
    FUN_004128d2(uVar5);
    iVar6 = *piVar3;
    uVar5 = FUN_0084f4ff();
    (**(code **)(iVar6 + 0x5c))(uVar5);
    fVar1 = *(float *)(param_1[4] + 0x2d0);
    fVar2 = *(float *)(param_1[4] + 0x2cc);
    FUN_0048f7f6();
    fVar7 = (float10)_CIsqrt();
    fVar7 = (float10)FUN_004873c3(_DAT_00d7218c,(float)fVar7);
    param_1[0x1a] = 1;
    param_1[0x37] = (int)(float)((float10)(fVar1 * fVar2) / fVar7);
  }
  if ((*(int *)(param_1[4] + 0x34c) != -1) && ((int *)param_1[-0x55] != (int *)0x0)) {
    (**(code **)(*(int *)param_1[-0x55] + 0x70))(*(int *)(param_1[4] + 0x34c));
  }
  return;
}


