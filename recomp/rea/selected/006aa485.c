// 006aa485 FUN_006aa485 [[006aa485, 006aa8b3]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_006aa485(void)

{
  float *pfVar1;
  float *pfVar2;
  float *pfVar3;
  float *pfVar4;
  int *piVar5;
  char cVar6;
  int iVar7;
  undefined4 uVar8;
  int extraout_ECX;
  int unaff_EBP;
  float10 fVar9;
  
  FUN_008adf27(0x138);
  cVar6 = (**(code **)(*(int *)(extraout_ECX + 0x194) + 0x120))();
  if ((cVar6 != '\0') || (*(char *)(extraout_ECX + 0x35c) != '\0')) {
    *(undefined4 *)(unaff_EBP + 0x14) = 0;
  }
  fVar9 = (float10)FUN_006aa2b5(7);
  *(float *)(unaff_EBP + -0x10) = (float)fVar9;
  if (*(float *)(extraout_ECX + 0x364) < *(float *)(extraout_ECX + 0x368)) {
    *(float *)(unaff_EBP + 0x1c) = *(float *)(extraout_ECX + 0x364) + *(float *)(unaff_EBP + 0x1c);
    *(undefined4 *)(extraout_ECX + 0x364) = *(undefined4 *)(unaff_EBP + 0x1c);
    *(float *)(unaff_EBP + -0x10) =
         ((*(float *)(unaff_EBP + -0x10) - *(float *)(extraout_ECX + 0x36c)) *
         *(float *)(unaff_EBP + 0x1c)) / *(float *)(extraout_ECX + 0x368) +
         *(float *)(extraout_ECX + 0x36c);
  }
  *(undefined4 *)(unaff_EBP + -0x2c) = 0;
  if (((*(char *)(unaff_EBP + 8) != '\0') && (*(float *)(extraout_ECX + 800) < 0.0)) &&
     (0.0 < *(float *)(extraout_ECX + 0x324))) {
    fVar9 = (float10)(**(code **)(**(int **)(extraout_ECX + 0x1a8) + 0x250))();
    *(float *)(unaff_EBP + -0x2c) =
         (float)((float10)*(float *)(extraout_ECX + 0x324) * (float10)_DAT_00d2b030 * fVar9);
    *(undefined4 *)(unaff_EBP + -0x10) = *(undefined4 *)(unaff_EBP + -0x2c);
  }
  if (*(float *)(unaff_EBP + 0xc) == 0.0) {
    fVar9 = (float10)(**(code **)(**(int **)(extraout_ECX + 0x1a8) + 0x228))();
  }
  else {
    fVar9 = (float10)(**(code **)(**(int **)(extraout_ECX + 0x1a8) + 0x224))();
  }
  *(float *)(unaff_EBP + 0x1c) = (float)fVar9;
  pfVar1 = (float *)(extraout_ECX + 0x2a4);
  *pfVar1 = (*(float *)(unaff_EBP + 0xc) - *pfVar1) * *(float *)(unaff_EBP + 0x1c) + *pfVar1;
  FUN_006ae15d(_DAT_00d7218c);
  if (*(float *)(unaff_EBP + 0x14) == 0.0) {
    fVar9 = (float10)(**(code **)(**(int **)(extraout_ECX + 0x1a8) + 0x228))();
  }
  else {
    fVar9 = (float10)(**(code **)(**(int **)(extraout_ECX + 0x1a8) + 0x224))();
  }
  *(float *)(unaff_EBP + 0x1c) = (float)fVar9;
  pfVar2 = (float *)(extraout_ECX + 0x2a0);
  *pfVar2 = (*(float *)(unaff_EBP + 0x14) - *pfVar2) * *(float *)(unaff_EBP + 0x1c) + *pfVar2;
  FUN_006ae15d(_DAT_00d7218c);
  pfVar3 = *(float **)(unaff_EBP + 0x18);
  *(float *)(unaff_EBP + 0x14) = *pfVar2;
  *(float *)(unaff_EBP + 0x1c) = *pfVar3 * *(float *)(unaff_EBP + 0x14);
  *(float *)(unaff_EBP + -0x40) = pfVar3[1] * *(float *)(unaff_EBP + 0x14);
  pfVar4 = *(float **)(unaff_EBP + 0x10);
  *(float *)(unaff_EBP + -0x3c) = pfVar3[2] * *(float *)(unaff_EBP + 0x14);
  *(float *)(unaff_EBP + 0x14) = *pfVar1;
  *(float *)(unaff_EBP + 0xc) = *pfVar4 * *(float *)(unaff_EBP + 0x14);
  *(float *)(unaff_EBP + 0x18) = pfVar4[1] * *(float *)(unaff_EBP + 0x14);
  *(float *)(unaff_EBP + 0x14) = pfVar4[2] * *(float *)(unaff_EBP + 0x14);
  *(float *)(unaff_EBP + 0xc) = *(float *)(unaff_EBP + 0xc) + *(float *)(unaff_EBP + 0x1c);
  *(float *)(unaff_EBP + 0x1c) = *(float *)(unaff_EBP + 0x18) + *(float *)(unaff_EBP + -0x40);
  *(float *)(unaff_EBP + 0x14) = *(float *)(unaff_EBP + 0x14) + *(float *)(unaff_EBP + -0x3c);
  *(undefined4 *)(unaff_EBP + -0x28) = *(undefined4 *)(unaff_EBP + 0xc);
  *(undefined4 *)(unaff_EBP + -0x24) = *(undefined4 *)(unaff_EBP + 0x1c);
  *(undefined4 *)(unaff_EBP + -0x20) = *(undefined4 *)(unaff_EBP + 0x14);
  *(float *)(unaff_EBP + 0x14) = *pfVar2 * *pfVar2 + *pfVar1 * *pfVar1;
  fVar9 = (float10)_CIsqrt();
  *(float *)(unaff_EBP + 0x14) = (float)fVar9;
  *(undefined4 *)(unaff_EBP + 0x14) = *(undefined4 *)(unaff_EBP + 0x14);
  if (1.0 < *(float *)(unaff_EBP + 0x14)) {
    *(float *)(unaff_EBP + 0x14) = 1.0 / *(float *)(unaff_EBP + 0x14);
    FUN_004975a8(*(undefined4 *)(unaff_EBP + 0x14));
  }
  piVar5 = *(int **)(extraout_ECX + 0x50);
  if (piVar5 == (int *)0x0) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z("response");
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z
              (
              "c:\\monkey\\bfh_main.heroes.game\\Projects\\bfh\\BFH_MainBranch\\Code\\BF2\\Game\\Objects\\Game\\Soldier.cpp"
              );
    *(undefined1 *)(unaff_EBP + -4) = 1;
    iVar7 = FUN_00864e67(5,unaff_EBP + -0x84,0xfa6,unaff_EBP + -0x68);
    *(undefined1 *)(unaff_EBP + -4) = 2;
    thunk_FUN_00402f3a(iVar7 + 0x40,"Soldier has no response physics node which it must have!");
    *(undefined1 *)(unaff_EBP + -4) = 1;
    FUN_0086527b();
    *(undefined1 *)(unaff_EBP + -4) = 0;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
  }
  if (*(char *)(unaff_EBP + 8) == '\0') {
    iVar7 = **(int **)(extraout_ECX + 0x1a8);
    *(float *)(unaff_EBP + -0x1c) = *(float *)(unaff_EBP + -0x28) * *(float *)(unaff_EBP + -0x10);
    *(float *)(unaff_EBP + -0x18) = *(float *)(unaff_EBP + -0x24) * *(float *)(unaff_EBP + -0x10);
    *(float *)(unaff_EBP + -0x14) = *(float *)(unaff_EBP + -0x20) * *(float *)(unaff_EBP + -0x10);
    fVar9 = (float10)(**(code **)(iVar7 + 0x218))();
    iVar7 = *piVar5;
    *(float *)(unaff_EBP + 8) = (float)fVar9;
    *(float *)(unaff_EBP + -0x28) = *(float *)(unaff_EBP + -0x1c) * *(float *)(unaff_EBP + 8);
    *(float *)(unaff_EBP + -0x24) = *(float *)(unaff_EBP + -0x18) * *(float *)(unaff_EBP + 8);
    *(float *)(unaff_EBP + -0x20) = *(float *)(unaff_EBP + -0x14) * *(float *)(unaff_EBP + 8);
    (**(code **)(iVar7 + 0x84))(unaff_EBP + -0x28);
  }
  else if ((*(float *)(extraout_ECX + 800) < 0.0) && (0.0 < *(float *)(extraout_ECX + 0x324))) {
    uVar8 = (**(code **)(**(int **)(extraout_ECX + 0x4c) + 0x58))();
    FUN_0044e15a(uVar8);
    *(undefined4 *)(unaff_EBP + 0xc) = *(undefined4 *)(unaff_EBP + -0x18);
    *(undefined4 *)(unaff_EBP + -0x18) = 0;
    FUN_0048f7f6();
    fVar9 = (float10)_CIsqrt();
    *(float *)(unaff_EBP + 8) = (float)fVar9;
    iVar7 = **(int **)(extraout_ECX + 0x1a8);
    *(undefined4 *)(unaff_EBP + 0x14) = *(undefined4 *)(unaff_EBP + 8);
    piVar5 = *(int **)(extraout_ECX + 0x4c);
    *(float *)(unaff_EBP + -0x1c) = *(float *)(unaff_EBP + -0x28) * *(float *)(unaff_EBP + -0x10);
    *(float *)(unaff_EBP + -0x18) = *(float *)(unaff_EBP + -0x10) * (float)_DAT_00d2b190;
    *(float *)(unaff_EBP + -0x14) = *(float *)(unaff_EBP + -0x20) * *(float *)(unaff_EBP + -0x10);
    fVar9 = (float10)(**(code **)(iVar7 + 0x218))();
    *(float *)(unaff_EBP + 8) = (float)fVar9;
    *(float *)(unaff_EBP + -0x4c) = *(float *)(unaff_EBP + -0x1c) * *(float *)(unaff_EBP + 8);
    *(float *)(unaff_EBP + -0x48) = *(float *)(unaff_EBP + -0x18) * *(float *)(unaff_EBP + 8);
    *(float *)(unaff_EBP + -0x44) = *(float *)(unaff_EBP + -0x14) * *(float *)(unaff_EBP + 8);
    (**(code **)(*piVar5 + 0x60))(unaff_EBP + -0x4c);
    uVar8 = (**(code **)(**(int **)(extraout_ECX + 0x4c) + 0x58))();
    FUN_0044e15a(uVar8);
    *(undefined4 *)(unaff_EBP + -0x34) = 0;
    FUN_0048f7f6();
    fVar9 = (float10)_CIsqrt();
    *(float *)(unaff_EBP + 8) = (float)fVar9;
    *(undefined4 *)(unaff_EBP + 8) = *(undefined4 *)(unaff_EBP + 8);
    if ((*(float *)(unaff_EBP + -0x2c) < *(float *)(unaff_EBP + 0x14)) &&
       (*(float *)(unaff_EBP + 0x14) < *(float *)(unaff_EBP + 8))) {
      *(float *)(unaff_EBP + 8) = *(float *)(unaff_EBP + 0x14) / *(float *)(unaff_EBP + 8);
      FUN_004975a8(*(undefined4 *)(unaff_EBP + 8));
      piVar5 = *(int **)(extraout_ECX + 0x4c);
      *(undefined4 *)(unaff_EBP + -0x34) = *(undefined4 *)(unaff_EBP + 0xc);
      (**(code **)(*piVar5 + 0x5c))(unaff_EBP + -0x38);
    }
  }
  return;
}


