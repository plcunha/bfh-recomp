// 006e746e FUN_006e746e [[006e746e, 006e75d2]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

char __thiscall
FUN_006e746e(int *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
            undefined4 param_5)

{
  float fVar1;
  int iVar2;
  char cVar3;
  char cVar4;
  int iVar5;
  float10 fVar6;
  float10 extraout_ST0;
  float10 extraout_ST0_00;
  undefined1 auStack_38 [12];
  undefined4 uStack_2c;
  float fStack_28;
  int *piStack_24;
  int *piStack_20;
  float fStack_1c;
  undefined8 uStack_c;
  
  uStack_c = (double)CONCAT44(param_1,param_1);
  cVar3 = '\0';
  if ((int *)param_1[9] != (int *)0x0) {
    iVar5 = *param_1;
    uStack_c = (double)ZEXT48(param_1);
    fStack_1c = (float)((int)&uStack_c + 4);
    iVar2 = *(int *)param_1[9];
    piStack_20 = param_1 + 0x1e;
    piStack_24 = param_1 + 0x16;
    fStack_28 = 2.702024e-38;
    uStack_2c = 0x6e74a9;
    fVar6 = (float10)FUN_006e59c4();
    fStack_28 = (float)fVar6;
    uStack_2c = 0;
    FUN_004874bd(auStack_38,param_2);
    fVar6 = (float10)(**(code **)(iVar5 + 0xa4))();
    cVar3 = (**(code **)(iVar2 + 0x20))(param_2,param_3,param_4,param_5,(float)fVar6);
    if (cVar3 != '\0') {
      iVar5 = param_1[0x30];
      if (iVar5 == 0) {
        iVar5 = 0;
      }
      else {
        iVar5 = *(int *)(iVar5 + 4);
      }
      if (iVar5 != 0) {
        iVar5 = param_1[0x30];
        if (iVar5 == 0) {
          iVar5 = 0;
        }
        else {
          iVar5 = *(int *)(iVar5 + 4);
        }
        if (iVar5 == 0) {
          iVar5 = 0;
        }
        else {
          iVar5 = iVar5 + -0x194;
        }
        fStack_1c = 1.0144008e-38;
        (**(code **)(*_DAT_011df2c0 + 0x14))();
        *(float *)(iVar5 + 0x1ec) = (float)extraout_ST0;
        *(undefined1 *)(iVar5 + 500) = 0;
        if ((int *)param_1[-0x52] != (int *)0x0) {
          fVar1 = *(float *)(param_1[4] + 0x2d0);
          fStack_1c = 1.0144064e-38;
          (**(code **)(*(int *)param_1[-0x52] + 0x58))();
          uStack_c = (double)(*(float *)(param_1[4] + 0x2cc) * fVar1);
          fStack_1c = 1.0144095e-38;
          FUN_0048f7f6();
          fStack_1c = 1.0144102e-38;
          fVar6 = (float10)_CIsqrt();
          fStack_1c = (float)fVar6;
          piStack_20 = (int *)_DAT_00d7218c;
          piStack_24 = (int *)0x6e75bb;
          FUN_004873c3();
          param_1[0x37] = (int)(float)((float10)uStack_c / extraout_ST0_00);
        }
      }
      goto LAB_006e75c4;
    }
  }
  if ((int *)param_1[5] != (int *)0x0) {
    fStack_1c = 1.0143866e-38;
    cVar4 = (**(code **)(*(int *)param_1[5] + 0x44))();
    if (cVar4 != '\0') {
      cVar3 = '\x01';
      goto LAB_006e75c4;
    }
  }
  fStack_1c = 0.0;
  piStack_20 = (int *)0x0;
  piStack_24 = (int *)0x1f;
  fStack_28 = 1.014391e-38;
  (**(code **)(param_1[-0x65] + 0x100))();
LAB_006e75c4:
  *(char *)((int)param_1 + 0xe1) = cVar3;
  return cVar3;
}


