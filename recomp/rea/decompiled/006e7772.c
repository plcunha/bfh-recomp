// 006e7772 FUN_006e7772 [[006e7772, 006e77a4] [006e77a6, 006e77cd]]

void __thiscall FUN_006e7772(int param_1,int *param_2)

{
  undefined4 uVar1;
  
  uVar1 = FUN_0092fbf9(&param_2);
  FUN_006e9aa1(uVar1);
  if ((param_2 != (int *)0x0) && (*param_2 = *param_2 + -1, *param_2 == 0)) {
                    /* WARNING: Subroutine does not return */
    _bf_free_memory_hfe_dice__YAXPAX_Z(param_2);
  }
  (**(code **)(*(int *)(param_1 + -0x194) + 0x54))(0x800,0);
  (**(code **)(*(int *)(param_1 + -0x194) + 0x174))(0x800,0);
  return;
}


