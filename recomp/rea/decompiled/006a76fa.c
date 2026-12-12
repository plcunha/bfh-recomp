// 006a76fa FUN_006a76fa [[006a76fa, 006a7739] [006a773b, 006a78ea]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __thiscall FUN_006a76fa(int *param_1,int *param_2)

{
  undefined4 uVar1;
  char cVar2;
  undefined4 uVar3;
  int *piVar4;
  int iVar5;
  int *piVar6;
  float10 fVar7;
  undefined4 uVar8;
  float fStack_1c;
  float fStack_14;
  int *piStack_8;
  
  piVar6 = param_2;
  if (param_2 == (int *)0x0) {
    uVar3 = 0;
  }
  else {
    uVar3 = (**(code **)(*param_2 + 0x18))(&piStack_8);
    FUN_0050163c(uVar3);
    if ((piStack_8 != (int *)0x0) && (*piStack_8 = *piStack_8 + -1, *piStack_8 == 0)) {
                    /* WARNING: Subroutine does not return */
      _bf_free_memory_hfe_dice__YAXPAX_Z(piStack_8);
    }
    *(undefined1 *)(param_1 + 0x2c) = 1;
    iVar5 = *piVar6;
    piVar6 = param_1 + -0x65;
    uVar3 = (**(code **)(*param_1 + 0x38))(0);
    cVar2 = (**(code **)(iVar5 + 0x58))(piVar6,uVar3);
    if (cVar2 == '\0') {
      param_2 = (int *)0x0;
      FUN_0050163c(&param_2);
      *(undefined1 *)(param_1 + 0x2c) = 0;
      uVar3 = 0;
    }
    else {
      (**(code **)(*piVar6 + 0x54))(2,0);
      piVar4 = (int *)(**(code **)(*param_1 + 0x10))();
      iVar5 = (**(code **)(*piVar4 + 0x108))();
      param_1[0x2d] = iVar5;
      iVar5 = (**(code **)(*piVar6 + 0x78))();
      FUN_0044e15a(iVar5 + 0x20);
      FUN_004975df();
      piStack_8 = (int *)(fStack_1c * 0.0 + 0.0 + fStack_14);
      fVar7 = (float10)FUN_0050e6d0(piStack_8);
      piStack_8 = (int *)(_DAT_0111e2c0 * (float)fVar7);
      piVar6 = piStack_8;
      if (fStack_1c <= 0.0) {
        piVar6 = (int *)-(float)piStack_8;
      }
      param_1[0x42] = (int)piVar6;
      iVar5 = 2;
      do {
        FUN_0079defb();
        piVar6 = param_2;
        iVar5 = iVar5 + -1;
      } while (iVar5 != 0);
      iVar5 = param_1[5];
      piStack_8 = *(int **)(iVar5 + 0x354);
      uVar3 = *(undefined4 *)(iVar5 + 0x34c);
      uVar1 = *(undefined4 *)(iVar5 + 0x350);
      iVar5 = (**(code **)(*param_2 + 0x2c0))();
      uVar8 = *(undefined4 *)(iVar5 + 0xf8);
      iVar5 = (**(code **)(*piVar6 + 0x2c0))(uVar8);
      FUN_0079e134(uVar1,uVar3,piStack_8,*(undefined4 *)(iVar5 + 0xfc),uVar8);
      FUN_0079e00c();
      iVar5 = (**(code **)(*param_1 + 0x4c))();
      if ((iVar5 != 0) && (iVar5 = (**(code **)(*(int *)param_1[5] + 0x184))(), iVar5 != 9)) {
        piVar6 = (int *)(**(code **)(*param_1 + 0x4c))();
        iVar5 = *piVar6;
        uVar3 = (**(code **)(*(int *)param_1[5] + 0x184))(0,0,1);
        (**(code **)(iVar5 + 0x18))(uVar3);
        piVar6 = param_2;
      }
      (**(code **)(param_1[2] + 0xc0))(piVar6,1);
      uVar3 = 1;
    }
  }
  return uVar3;
}


