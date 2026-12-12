// 0084ea48 FUN_0084ea48 [[0084ea48, 0084ec72]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_0084ea48(int param_1)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  int *piVar4;
  float *pfVar5;
  float10 extraout_ST0;
  float10 fVar6;
  float fStack00000004;
  int iStack_c;
  int *piStack_8;
  
  iStack_c = param_1;
  piStack_8 = (int *)param_1;
  piStack_8 = (int *)(**(code **)(*_DAT_011d99dc + 0x34))();
  *(undefined4 *)(param_1 + 0x20) = 0;
  pfVar5 = (float *)(param_1 + 0x18);
  *(undefined4 *)(param_1 + 0x1c) = 0;
  *pfVar5 = 0.0;
  *(undefined4 *)(param_1 + 0x14) = *(undefined4 *)(param_1 + 0x10);
  iVar2 = FUN_008ae646();
  *(int *)(param_1 + 0xcc) = *(int *)(param_1 + 0xcc) + iVar2;
  piVar4 = (int *)**(int **)(param_1 + 0xdc);
  iVar2 = 0;
  fVar6 = extraout_ST0;
  if (piVar4 != *(int **)(param_1 + 0xdc)) {
    while (*(uint *)((int)piVar4 + 0x10) < *(uint *)(param_1 + 0xcc)) {
      uVar3 = *(int *)(param_1 + 200) - *(uint *)((int)piVar4 + 0x10);
      if (uVar3 < 0x80000000) {
        fStack00000004 = (float)(int)uVar3;
        if ((int)uVar3 < 0) {
          fStack00000004 = fStack00000004 + _DAT_00d26090;
        }
        fStack00000004 = fStack00000004 / (float)_DAT_00d2b180;
        if ((float)_DAT_00d784c8 < fStack00000004) {
          fStack00000004 = (float)_DAT_00d784c8;
        }
      }
      else {
        fStack00000004 = (float)fVar6;
      }
      iVar1 = *(int *)((int)piVar4 + 8);
      if (iVar1 < 0xf) {
        if (iVar1 == 0xe) {
          if ((*(byte *)((int)piVar4 + 0xc) & 0x80) == 0) {
            *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) & 0xfffffffb;
          }
          else {
            *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 4;
            *(float *)(param_1 + 0x50) = fStack00000004;
          }
        }
        else if (iVar1 == 0) {
          *pfVar5 = (float)*(int *)((int)piVar4 + 0xc) + *pfVar5;
        }
        else if (iVar1 == 4) {
          *(float *)(param_1 + 0x1c) =
               (float)*(int *)((int)piVar4 + 0xc) + *(float *)(param_1 + 0x1c);
        }
        else if (iVar1 == 8) {
          *(float *)(param_1 + 0x20) =
               (float)*(int *)((int)piVar4 + 0xc) + *(float *)(param_1 + 0x20);
        }
        else if (iVar1 == 0xc) {
          if ((*(byte *)((int)piVar4 + 0xc) & 0x80) == 0) {
            *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) & 0xfffffffe;
          }
          else {
            *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 1;
            *(float *)(param_1 + 0x48) = fStack00000004;
          }
        }
        else if (iVar1 == 0xd) {
          if ((*(byte *)((int)piVar4 + 0xc) & 0x80) == 0) {
            *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) & 0xfffffffd;
          }
          else {
            *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 2;
            *(float *)(param_1 + 0x4c) = fStack00000004;
          }
        }
      }
      else if (iVar1 == 0xf) {
        if ((*(byte *)((int)piVar4 + 0xc) & 0x80) == 0) {
          *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) & 0xfffffff7;
        }
        else {
          *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 8;
          *(float *)(param_1 + 0x54) = fStack00000004;
        }
      }
      else if (iVar1 == 0x10) {
        if ((*(byte *)((int)piVar4 + 0xc) & 0x80) == 0) {
          *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) & 0xffffffef;
        }
        else {
          *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 0x10;
          *(float *)(param_1 + 0x58) = fStack00000004;
        }
      }
      else if (iVar1 == 0x11) {
        if ((*(byte *)((int)piVar4 + 0xc) & 0x80) == 0) {
          *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) & 0xffffffdf;
        }
        else {
          *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 0x20;
          *(float *)(param_1 + 0x5c) = fStack00000004;
        }
      }
      else if (iVar1 == 0x12) {
        if ((*(byte *)((int)piVar4 + 0xc) & 0x80) == 0) {
          *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) & 0xffffffbf;
        }
        else {
          *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 0x40;
          *(float *)(param_1 + 0x60) = fStack00000004;
        }
      }
      else if (iVar1 == 0x13) {
        if ((*(byte *)((int)piVar4 + 0xc) & 0x80) == 0) {
          *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) & 0xffffff7f;
        }
        else {
          *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 0x80;
          *(float *)(param_1 + 100) = fStack00000004;
        }
      }
      *(undefined4 *)(param_1 + 0x100) = *(undefined4 *)((int)piVar4 + 0x14);
      FUN_0081fb53(&iStack_c,**(undefined4 **)(param_1 + 0xdc));
      piVar4 = (int *)**(int **)(param_1 + 0xdc);
      if (piVar4 == *(int **)(param_1 + 0xdc)) break;
      fVar6 = (float10)0;
    }
  }
  do {
    fVar6 = (float10)(**(code **)(*piStack_8 + 0x9c))(iVar2);
    iVar2 = iVar2 + 1;
    *pfVar5 = (float)(fVar6 * (float10)*pfVar5);
    pfVar5 = pfVar5 + 1;
  } while (iVar2 < 4);
  return;
}


