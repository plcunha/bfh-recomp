// 006a8934 FUN_006a8934 [[006a8934, 006a898b] [006a898e, 006a8a88]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

float10 FUN_006a8934(void)

{
  code *pcVar1;
  int iVar2;
  int *piVar3;
  int *piVar4;
  int extraout_ECX;
  int unaff_EBP;
  float10 fVar5;
  
  FUN_008adf27(0x104);
  piVar4 = (int *)(extraout_ECX + 0x194);
  iVar2 = (**(code **)(*piVar4 + 0x10))();
  if (iVar2 == 0) {
    fVar5 = (float10)1;
  }
  else {
    piVar3 = (int *)(**(code **)(*piVar4 + 0x10))();
    iVar2 = (**(code **)(*piVar3 + 0x1e8))(0);
    if (iVar2 == 0) {
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dee214);
      *(undefined4 *)(unaff_EBP + -4) = 0;
      __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dee238);
      *(undefined1 *)(unaff_EBP + -4) = 1;
      iVar2 = FUN_00864e67(5,unaff_EBP + -0x34,0x119b,unaff_EBP + -0x50);
      *(undefined1 *)(unaff_EBP + -4) = 2;
      thunk_FUN_00402f3a(iVar2 + 0x40,&UNK_00dee1f4);
      *(undefined1 *)(unaff_EBP + -4) = 1;
      FUN_0086527b();
      *(undefined1 *)(unaff_EBP + -4) = 0;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
      __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    }
    else {
      piVar3 = (int *)(**(code **)(*piVar4 + 0x10))();
      iVar2 = (**(code **)(*piVar3 + 0x1e8))(0);
      if (iVar2 == 0) {
        pcVar1 = (code *)swi(3);
        fVar5 = (float10)(*pcVar1)();
        return fVar5;
      }
    }
    piVar3 = (int *)(**(code **)(*piVar4 + 0x10))();
    fVar5 = (float10)(**(code **)(*piVar3 + 0xb0))();
    *(float *)(unaff_EBP + -0x18) = (float)fVar5;
    piVar4 = (int *)(**(code **)(*piVar4 + 0x10))();
    piVar4 = (int *)(**(code **)(*piVar4 + 0x1e8))(0);
    fVar5 = (float10)(**(code **)(*piVar4 + 0x60))();
    *(float *)(unaff_EBP + -0x14) = (float)fVar5;
    *(undefined4 *)(unaff_EBP + -0x10) = 0x3f800000;
    if (*(float *)(unaff_EBP + -0x18) < *(float *)(unaff_EBP + -0x14)) {
      *(float *)(unaff_EBP + -0x10) = *(float *)(unaff_EBP + -0x18) / *(float *)(unaff_EBP + -0x14);
    }
    (**(code **)(*(int *)(extraout_ECX + 0x198) + 0x14))(*(undefined4 *)(extraout_ECX + 0x24c));
    piVar4 = (int *)FUN_0050e7ad();
    if (piVar4 != (int *)0x0) {
      fVar5 = (float10)(**(code **)(*piVar4 + 0x154))();
      *(float *)(unaff_EBP + -0x10) = (float)(fVar5 * (float10)*(float *)(unaff_EBP + -0x10));
    }
    fVar5 = (float10)*(float *)(unaff_EBP + -0x10);
  }
  return fVar5;
}


