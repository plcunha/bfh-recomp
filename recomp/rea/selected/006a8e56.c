// 006a8e56 FUN_006a8e56 [[006a8e56, 006a926f]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_006a8e56(void)

{
  float fVar1;
  char cVar2;
  int *piVar3;
  int *piVar4;
  int iVar5;
  int iVar6;
  undefined4 uVar7;
  undefined4 *puVar8;
  int extraout_ECX;
  int unaff_EBP;
  float10 fVar9;
  
  FUN_008adf27(0x180);
  if (*(int *)(extraout_ECX + 0x2cc) != 0) goto LAB_006a925d;
  if (*(int *)(extraout_ECX + 0x27c) == 0) {
    iVar5 = 0;
  }
  else {
    iVar5 = *(int *)(*(int *)(extraout_ECX + 0x27c) + 4);
  }
  if (iVar5 == 0) {
    fVar9 = (float10)FUN_00406680(*(undefined4 *)(extraout_ECX + 0x2b8),
                                  -*(float *)(PTR_DAT_0111e37c + 4),
                                  *(undefined4 *)(PTR_DAT_0111e37c + 4));
    puVar8 = _DAT_0111e384;
    *(float *)(extraout_ECX + 0x2b8) = (float)fVar9;
    fVar9 = (float10)FUN_00406680(*(undefined4 *)(extraout_ECX + 0x2b0),*_DAT_0111e380,*puVar8);
    *(float *)(extraout_ECX + 0x2b0) = (float)fVar9;
  }
  puVar8 = _DAT_0111e384;
  *(float *)(unaff_EBP + 0x44) = *(float *)(extraout_ECX + 700) + *(float *)(extraout_ECX + 0x2b8);
  *(float *)(unaff_EBP + 0x48) = *(float *)(extraout_ECX + 0x2b4) + *(float *)(extraout_ECX + 0x2b0)
  ;
  fVar9 = (float10)FUN_00406680(*(undefined4 *)(unaff_EBP + 0x48),*_DAT_0111e380,*puVar8);
  *(float *)(unaff_EBP + 0x48) = (float)fVar9;
  if (iVar5 != 0) {
    piVar3 = (int *)(**(code **)(**(int **)(iVar5 + 0x24) + 0xc))(DAT_00e99828);
    *(int **)(unaff_EBP + 0x4c) = piVar3;
    if (piVar3 != (int *)0x0) {
      fVar9 = (float10)(**(code **)(*piVar3 + 0xf8))();
      *(float *)(unaff_EBP + 0x38) = (float)fVar9;
      fVar9 = (float10)(**(code **)(*piVar3 + 0xf0))();
      *(float *)(unaff_EBP + 0x40) = (float)fVar9;
      fVar1 = *(float *)(unaff_EBP + 0x44) + *(float *)(extraout_ECX + 0x29c);
      if (fVar1 <= *(float *)(unaff_EBP + 0x38)) {
        if (fVar1 < *(float *)(unaff_EBP + 0x40)) {
          fVar1 = *(float *)(unaff_EBP + 0x40);
          goto LAB_006a8f93;
        }
      }
      else {
        fVar1 = *(float *)(unaff_EBP + 0x38);
LAB_006a8f93:
        *(float *)(unaff_EBP + 0x44) = fVar1 - *(float *)(extraout_ECX + 0x29c);
        *(undefined4 *)(extraout_ECX + 0x2b8) = *(undefined4 *)(unaff_EBP + 0x44);
      }
      piVar4 = (int *)(**(code **)(*(int *)(extraout_ECX + 0x194) + 0x10))();
      if (piVar4 == (int *)0x0) {
LAB_006a8fe9:
        uVar7 = 0;
      }
      else {
        iVar5 = (**(code **)(*piVar4 + 0xc4))();
        iVar6 = (**(code **)(*piVar4 + 0x54))();
        if ((iVar5 == iVar6) ||
           (cVar2 = (**(code **)(*(int *)(extraout_ECX + 0x194) + 0x150))(), cVar2 == '\0')) {
          piVar3 = *(int **)(unaff_EBP + 0x4c);
          goto LAB_006a8fe9;
        }
        piVar3 = *(int **)(unaff_EBP + 0x4c);
        uVar7 = 1;
      }
      iVar5 = *piVar3;
      *(double *)(unaff_EBP + 0x3c) = (double)*(float *)(unaff_EBP + 0x48);
      fVar9 = (float10)(**(code **)(iVar5 + 0x108))(uVar7);
      if ((float10)*(double *)(unaff_EBP + 0x3c) <= fVar9) {
        if (piVar4 == (int *)0x0) {
LAB_006a9084:
          uVar7 = 0;
        }
        else {
          iVar5 = (**(code **)(*piVar4 + 0xc4))();
          iVar6 = (**(code **)(*piVar4 + 0x54))();
          if ((iVar5 == iVar6) ||
             (cVar2 = (**(code **)(*(int *)(extraout_ECX + 0x194) + 0x150))(), cVar2 == '\0')) {
            piVar3 = *(int **)(unaff_EBP + 0x4c);
            goto LAB_006a9084;
          }
          piVar3 = *(int **)(unaff_EBP + 0x4c);
          uVar7 = 1;
        }
        iVar5 = *piVar3;
        *(double *)(unaff_EBP + 0x3c) = (double)*(float *)(unaff_EBP + 0x48);
        fVar9 = (float10)(**(code **)(iVar5 + 0x100))(uVar7);
        if (fVar9 <= (float10)*(double *)(unaff_EBP + 0x3c)) goto LAB_006a90e6;
        if (piVar4 == (int *)0x0) {
LAB_006a90d6:
          uVar7 = 0;
        }
        else {
          uVar7 = (**(code **)(*piVar4 + 0xc4))();
          iVar5 = *piVar4;
          *(undefined4 *)(unaff_EBP + 0x40) = uVar7;
          iVar5 = (**(code **)(iVar5 + 0x54))();
          if ((*(int *)(unaff_EBP + 0x40) == iVar5) ||
             (cVar2 = (**(code **)(*(int *)(extraout_ECX + 0x194) + 0x150))(), cVar2 == '\0'))
          goto LAB_006a90d6;
          uVar7 = 1;
        }
        fVar9 = (float10)(**(code **)(*piVar3 + 0x100))(uVar7);
      }
      else {
        if (piVar4 == (int *)0x0) {
LAB_006a903b:
          uVar7 = 0;
        }
        else {
          uVar7 = (**(code **)(*piVar4 + 0xc4))();
          iVar5 = *piVar4;
          *(undefined4 *)(unaff_EBP + 0x40) = uVar7;
          iVar5 = (**(code **)(iVar5 + 0x54))();
          if ((*(int *)(unaff_EBP + 0x40) == iVar5) ||
             (cVar2 = (**(code **)(*(int *)(extraout_ECX + 0x194) + 0x150))(), cVar2 == '\0'))
          goto LAB_006a903b;
          uVar7 = 1;
        }
        fVar9 = (float10)(**(code **)(*piVar3 + 0x108))(uVar7);
      }
      *(float *)(unaff_EBP + 0x48) = (float)fVar9;
    }
  }
LAB_006a90e6:
  piVar3 = *(int **)(**(int **)(extraout_ECX + 0x23c) + 0x10);
  if (piVar3 == (int *)0x0) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec880);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dec888);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar5 = FUN_00864e67(5,unaff_EBP + 0x1c,0x68b,unaff_EBP);
    *(undefined1 *)(unaff_EBP + -4) = 2;
    thunk_FUN_00402f3a(iVar5 + 0x40,&UNK_00dec864);
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  piVar3 = (int *)(**(code **)(*piVar3 + 0xc))(DAT_00e9958c);
  iVar5 = *(int *)(extraout_ECX + 0x2a8);
  if (*(int *)(extraout_ECX + 0x34) != 0) {
    iVar5 = 1;
  }
  uVar7 = (**(code **)(*piVar3 + 0xdc))();
  *(undefined4 *)(unaff_EBP + 0x40) = uVar7;
  FUN_00469c37();
  FUN_0047539b();
  FUN_00850216(*(undefined4 *)(unaff_EBP + 0x48));
  FUN_00469c37();
  FUN_0047539b();
  FUN_0085026e(*(undefined4 *)(unaff_EBP + 0x44));
  FUN_00469c37();
  FUN_0047539b();
  FUN_0085053d(unaff_EBP + -0xcc,unaff_EBP + -0x8c);
  puVar8 = _DAT_0111e3d0;
  if ((iVar5 != 1) && (puVar8 = _DAT_0111e3cc, iVar5 != 2)) {
    puVar8 = _DAT_0111e3d4;
  }
  *(undefined4 *)(unaff_EBP + 0x4c) = *puVar8;
  FUN_00488a41(*(undefined4 *)(unaff_EBP + 0x40),
               (iVar5 + 0x3f) * 0xc + *(int *)(extraout_ECX + 0x1a8),
               *(undefined4 *)(unaff_EBP + 0x4c));
  (**(code **)(*piVar3 + 0xe8))(unaff_EBP + -0x4c);
LAB_006a925d:
  ExceptionList = *(void **)(unaff_EBP + -0xc);
  return;
}


