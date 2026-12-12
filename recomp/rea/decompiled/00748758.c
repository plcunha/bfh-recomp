// 00748758 FUN_00748758 [[00748758, 00748927]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __thiscall FUN_00748758(int *param_1,undefined4 param_2)

{
  char cVar1;
  undefined4 uVar2;
  int *piVar3;
  int iVar4;
  float *pfVar5;
  float10 fVar6;
  float fStack_88;
  float fStack_84;
  float fStack_80;
  float fStack_78;
  float fStack_74;
  float fStack_70;
  float afStack_68 [3];
  undefined1 auStack_5c [12];
  undefined *puStack_50;
  undefined4 uStack_4c;
  undefined4 uStack_48;
  undefined1 uStack_44;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  float fStack_38;
  float fStack_34;
  float fStack_30;
  undefined4 uStack_2c;
  float fStack_28;
  float fStack_24;
  float fStack_20;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  char cStack_6;
  undefined1 uStack_5;
  
  uVar2 = FUN_0084f4ff();
  FUN_0044e15a(uVar2);
  piVar3 = (int *)(**(code **)(*_DAT_011fd0b4 + 0x30))();
  if (piVar3 != (int *)0x0) {
    iVar4 = (**(code **)(*piVar3 + 0x54))();
    if (iVar4 != 0) {
      (**(code **)(*piVar3 + 0x54))();
      uVar2 = (**(code **)(*param_1 + 0x10))(0);
      FUN_00473d18(uVar2);
      uStack_2c = 0;
      uVar2 = FUN_0084f4ff();
      FUN_0044e15a(uVar2);
      uVar2 = FUN_0084f4ff();
      FUN_0044e15a(uVar2);
      uStack_4c = FUN_0091cb47();
      fStack_c = _DAT_00d51258;
      uStack_3c = 0;
      fStack_30 = (float)_DAT_00d2b180;
      fStack_38 = fStack_88 * fStack_30;
      fStack_34 = fStack_84 * fStack_30;
      puStack_50 = &UNK_00dfbe74;
      uStack_48 = 0x100;
      fStack_30 = fStack_30 * fStack_80;
      uStack_44 = 0;
      uStack_40 = 0;
      uStack_5 = 0;
      fStack_1c = fStack_78 + fStack_38;
      fStack_18 = fStack_74 + fStack_34;
      fStack_14 = fStack_70 + fStack_30;
      cStack_6 = (**(code **)(*_DAT_011d8368 + 0x8c))
                           (&fStack_78,&fStack_1c,&fStack_28,&uStack_3c,auStack_5c,&uStack_5,1);
      if (cStack_6 != '\0') {
        fStack_1c = fStack_28 - fStack_78;
        fStack_18 = fStack_24 - fStack_74;
        fStack_14 = fStack_20 - fStack_70;
        FUN_0048f7f6();
        fVar6 = (float10)_CIsqrt();
        fStack_10 = (float)fVar6;
        if (fStack_10 <= (float)_DAT_00d2b180) {
          fStack_c = fStack_10;
        }
      }
      fStack_1c = fStack_88 * fStack_c;
      fStack_18 = fStack_84 * fStack_c;
      fStack_14 = fStack_80 * fStack_c;
      cVar1 = (**(code **)(*_DAT_011fd0ac + 0x70))
                        (&uStack_2c,&fStack_28,auStack_5c,&uStack_40,&fStack_78,&fStack_1c,
                         &puStack_50,1,0,0,1,0);
      if ((cStack_6 != '\0') || (cVar1 != '\0')) {
        pfVar5 = &fStack_28;
        goto LAB_00748912;
      }
    }
  }
  pfVar5 = afStack_68;
LAB_00748912:
  FUN_0044e15a(pfVar5);
  return param_2;
}


