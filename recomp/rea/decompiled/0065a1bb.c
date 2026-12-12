// 0065a1bb FUN_0065a1bb [[0065a1bb, 0065a2af]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_0065a1bb(int param_1)

{
  int *piVar1;
  int *piVar2;
  undefined4 uVar3;
  float10 fVar4;
  float afStack_1c [3];
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  fStack_c = *(float *)(param_1 + 0x24);
  piVar2 = (int *)FUN_0091cb47();
  piVar1 = *(int **)(param_1 + 0x34);
  fStack_8 = 0.0;
  FUN_0044e15a(param_1 + 0x198);
  if (*(char *)((int)fStack_c + 0x314) != '\0') {
    if ((piVar2 != (int *)0x0) && (piVar1 != piVar2)) {
      fStack_c = (float)(**(code **)(*piVar2 + 0x78))();
      (**(code **)(*piVar1 + 0x78))();
      fVar4 = (float10)FUN_0048f7d2((int)fStack_c + 0x20);
      fStack_10 = (float)fVar4;
      uVar3 = (**(code **)(*piVar2 + 0x78))();
      (**(code **)(*piVar1 + 0x78))();
      fVar4 = (float10)FUN_0048f7d2(uVar3);
      fStack_c = (float)fVar4;
      fVar4 = (float10)FUN_00406680(fStack_c,_DAT_00d2b170,0x3f800000);
      fVar4 = (float10)FUN_00658d67((float)fVar4);
      fStack_c = (float)fVar4;
      fStack_8 = _DAT_0111ad68 * fStack_c;
      if (fStack_10 < 0.0) {
        fStack_8 = (float)_DAT_00dcae28 - fStack_8;
      }
    }
    afStack_1c[0] = afStack_1c[0] - fStack_8;
  }
  FUN_00659d95(afStack_1c);
  return;
}


