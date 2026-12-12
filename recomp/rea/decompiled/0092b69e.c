// 0092b69e FUN_0092b69e [[0092b69e, 0092b79c]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __fastcall FUN_0092b69e(int *param_1)

{
  uint uVar1;
  float fVar2;
  int *piVar3;
  float10 fVar4;
  float10 fVar5;
  float fStack_8;
  
  uVar1 = param_1[5];
  if ((uVar1 & 1) == 0) {
    if ((uVar1 & 0x20000000) != 0) {
      fStack_8 = 0.0;
      if ((int *)param_1[0x12] != (int *)0x0) {
        fVar4 = (float10)(**(code **)(*(int *)param_1[0x12] + 0x74))();
        fStack_8 = (float)fVar4;
      }
      fVar4 = (float10)(**(code **)(*param_1 + 0x94))();
      fStack_8 = (float)(fVar4 + (float10)fStack_8);
      for (piVar3 = (int *)(**(code **)(*param_1 + 0xec))(); piVar3 != (int *)0x0;
          piVar3 = (int *)piVar3[0xe]) {
        fVar4 = (float10)(**(code **)(*piVar3 + 0x90))();
        if (0.0 < (float)fVar4) {
          (**(code **)(*piVar3 + 0xdc))();
          FUN_0048f7f6();
          fVar5 = (float10)_CIsqrt();
          fVar2 = (float)fVar5 + (float)fVar4;
          if (fStack_8 < fVar2) {
            fStack_8 = fVar2;
          }
        }
      }
      if ((float)_DAT_00dcade0 < ABS(fStack_8 - (float)param_1[0x45])) {
        param_1[5] = param_1[5] | 0x100000;
        param_1[0x45] = (int)fStack_8;
      }
      param_1[5] = param_1[5] & 0xdfffffff;
    }
    fVar4 = (float10)(float)param_1[0x45];
  }
  else {
    fVar4 = (float10)0;
    param_1[0x45] = (int)(float)fVar4;
    param_1[5] = uVar1 | 0x20000000;
  }
  return fVar4;
}


