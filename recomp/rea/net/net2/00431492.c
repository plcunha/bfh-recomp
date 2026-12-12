// 00431492 FUN_00431492 [[00431473, 0043148c] [00431492, 004314a0] [004314bc, 004314c3]]

/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Instruction at (ram,0x00431493) overlaps instruction at (ram,0x00431492)
    */
/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void __fastcall FUN_00431492(int param_1,int param_2)

{
  int *piVar1;
  int in_EAX;
  int extraout_ECX;
  int unaff_EBX;
  int unaff_EBP;
  int unaff_ESI;
  
  piVar1 = (int *)(unaff_EBX + -0x41ff039b);
  *piVar1 = *piVar1 + in_EAX;
  if (param_1 == 1 || *piVar1 == 0) {
    *(int *)(unaff_ESI + -0x73) = *(int *)(unaff_ESI + -0x73) + param_2;
                    /* WARNING: Bad instruction - Truncating control flow here */
    halt_baddata();
  }
  FUN_008adf27();
  if (*(int *)(unaff_EBP + 8) == 1) {
    __0__basic_istringstream_DU__char_traits_D_std__V__allocator_D_2__std__QAE_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__1_H_Z
              (*(undefined4 *)(unaff_EBP + 0xc),1,1);
    *(undefined4 *)(unaff_EBP + -4) = 0;
    __5__basic_istream_DU__char_traits_D_std___std__QAEAAV01_AA_N_Z(0x116d9e0);
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    *(undefined4 *)(extraout_ECX + 0x24) = 0x116d9e0;
    ___D__basic_istringstream_DU__char_traits_D_std__V__allocator_D_2__std__QAEXXZ();
  }
  return;
}


