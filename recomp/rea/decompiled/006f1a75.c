// 006f1a75 FUN_006f1a75 [[006f1a75, 006f23f6]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006f1a75(int *param_1,float param_2,uint param_3)

{
  char cVar1;
  undefined1 uVar2;
  int *piVar3;
  undefined4 uVar4;
  uint uVar5;
  int *piVar6;
  int iVar7;
  undefined4 *puVar8;
  undefined4 uVar9;
  undefined4 uStack_8;
  
  if ((param_3 & 4) == 0) {
    if (*(char *)(param_1[0x91] + 0x32d) != '\0') {
      FUN_006f129a(8,0);
    }
    piVar3 = (int *)(**(code **)(param_1[0x71] + 0x84))(0);
    if ((char)param_1[0x8a] != '\0') {
      if (piVar3 != (int *)0x0) {
        puVar8 = (undefined4 *)&UNK_00dfffd8;
        do {
          (**(code **)(*piVar3 + 0x26c))(*puVar8);
          piVar6 = piVar3;
          uVar4 = FUN_0079deec(piVar3);
          FUN_006f129a(uVar4,piVar6);
          puVar8 = puVar8 + 1;
        } while ((int)puVar8 < 0xdfffe4);
      }
      if ((((char)param_1[0x92] != '\0') && (uVar5 = FUN_008649c7(), (uint)param_1[0x93] < uVar5))
         && ((((uVar5 = FUN_008649c7(), uVar5 < (uint)param_1[0x8b] ||
               (((int *)param_1[0x7a] != (int *)0x0 &&
                (cVar1 = (**(code **)(*(int *)param_1[0x7a] + 0x6c))(0), cVar1 != '\0')))) ||
              (((int *)param_1[0x76] != (int *)0x0 &&
               (cVar1 = (**(code **)(*(int *)param_1[0x76] + 0x6c))(0), cVar1 != '\0')))) ||
             (((((int *)param_1[0x78] != (int *)0x0 &&
                (cVar1 = (**(code **)(*(int *)param_1[0x78] + 0x6c))(0), cVar1 != '\0')) ||
               (((int *)param_1[0x7e] != (int *)0x0 &&
                (cVar1 = (**(code **)(*(int *)param_1[0x7e] + 0x6c))(0), cVar1 != '\0')))) ||
              (cVar1 = (**(code **)(param_1[0x71] + 0x2c))(), cVar1 != '\0')))))) {
        piVar6 = param_1 + 0x71;
        cVar1 = (**(code **)(*piVar6 + 0x30))();
        if ((cVar1 != '\0') && (cVar1 = (**(code **)(*piVar6 + 0x2c))(), cVar1 != '\0')) {
          (**(code **)(*piVar6 + 0x60))(0,param_1[0x94]);
        }
      }
      if ((((((char)param_1[0x92] != '\0') && (uVar5 = FUN_008649c7(), (uint)param_1[0x93] < uVar5))
           && (uVar5 = FUN_008649c7(), (uint)param_1[0x8b] <= uVar5)) &&
          ((((int *)param_1[0x7a] == (int *)0x0 ||
            (cVar1 = (**(code **)(*(int *)param_1[0x7a] + 0x6c))(0), cVar1 == '\0')) &&
           (((int *)param_1[0x76] == (int *)0x0 ||
            (cVar1 = (**(code **)(*(int *)param_1[0x76] + 0x6c))(0), cVar1 == '\0')))))) &&
         (((((int *)param_1[0x78] == (int *)0x0 ||
            (cVar1 = (**(code **)(*(int *)param_1[0x78] + 0x6c))(0), cVar1 == '\0')) &&
           (((int *)param_1[0x7e] == (int *)0x0 ||
            (cVar1 = (**(code **)(*(int *)param_1[0x7e] + 0x6c))(0), cVar1 == '\0')))) &&
          (cVar1 = (**(code **)(param_1[0x71] + 0x2c))(), cVar1 == '\0')))) {
        FUN_006ee72f();
      }
    }
    cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))();
    uVar4 = 0;
    if ((((cVar1 == '\0') && (piVar3 != (int *)0x0)) &&
        (piVar6 = (int *)(**(code **)(*_DAT_011fd0b4 + 0x30))(), piVar3 != piVar6)) &&
       (((int *)param_1[0x7a] != (int *)0x0 &&
        (iVar7 = (**(code **)(*(int *)param_1[0x7a] + 0xe4))(), iVar7 != 2)))) {
      *(undefined1 *)(param_1 + 0xa5) = 0;
    }
    if (param_1[0x9b] != 0) {
      cVar1 = (**(code **)(param_1[0x71] + 0x198))();
      if ((cVar1 == '\0') || (cVar1 = (**(code **)(*(int *)param_1[0x7a] + 0x11c))(), cVar1 != '\0')
         ) {
        iVar7 = (**(code **)(param_1[0x71] + 0x84))(0);
        if ((iVar7 != 0) &&
           (((piVar3 = (int *)FUN_0091caa0(), piVar3 != (int *)0x0 &&
             (iVar7 = (**(code **)(*(int *)piVar3[9] + 0x10))(), iVar7 == _DAT_00e99668)) &&
            (piVar3 = (int *)(**(code **)(*piVar3 + 0xc))(_DAT_00e9982c), piVar3 != (int *)0x0)))) {
          (**(code **)(*piVar3 + 0x80))(param_1[0x9b],0);
        }
        param_1[0x9b] = 0;
        return;
      }
    }
    if ((char)param_1[0x9c] == '\0') {
      piVar3 = (int *)FUN_00465d6f();
      uVar5 = FUN_008649c7();
      if (((((uint)param_1[0x8b] <= uVar5) &&
           (((int *)param_1[0x7a] == (int *)0x0 ||
            (cVar1 = (**(code **)(*(int *)param_1[0x7a] + 0x6c))(0), cVar1 == '\0')))) &&
          (((int *)param_1[0x76] == (int *)0x0 ||
           (cVar1 = (**(code **)(*(int *)param_1[0x76] + 0x6c))(0), cVar1 == '\0')))) &&
         ((((((int *)param_1[0x78] == (int *)0x0 ||
             (cVar1 = (**(code **)(*(int *)param_1[0x78] + 0x6c))(0), cVar1 == '\0')) &&
            (((int *)param_1[0x7e] == (int *)0x0 ||
             (cVar1 = (**(code **)(*(int *)param_1[0x7e] + 0x6c))(0), cVar1 == '\0')))) &&
           (cVar1 = (**(code **)(param_1[0x71] + 0x2c))(), cVar1 == '\0')) &&
          (((piVar3 == (int *)0x0 || (iVar7 = (**(code **)(*piVar3 + 0x10))(), iVar7 == 0)) ||
           ((piVar6 = (int *)(**(code **)(*piVar3 + 0x7c))(0), piVar6 != param_1 &&
            ((piVar6 = (int *)(**(code **)(*piVar3 + 0x7c))(1), piVar6 != param_1 &&
             (piVar6 = (int *)(**(code **)(*piVar3 + 0x7c))(2), piVar6 != param_1)))))))))) {
        param_1[0x8f] = (int)((float)param_1[0x8f] - param_2);
      }
      if ((float)param_1[0x8f] < 0.0) {
        (**(code **)(*param_1 + 0x54))(0,0x800);
        if ((int *)param_1[0x79] != (int *)0x0) {
          (**(code **)(*(int *)param_1[0x79] + 0x30))(0);
        }
      }
      if ((char)param_1[0x8a] != '\0') {
        uVar9 = 0;
        uStack_8 = 0;
        uVar2 = 1;
        if (param_1[0x7a] != 0) {
          uVar4 = (**(code **)(param_1[0x71] + 0xc0))(0);
          uVar9 = (**(code **)(param_1[0x71] + 0xcc))();
          (**(code **)(*(int *)param_1[0x7a] + 0xdc))();
        }
        if ((int *)param_1[0x76] != (int *)0x0) {
          (**(code **)(*(int *)param_1[0x76] + 0xd0))(uVar4,uVar9);
          (**(code **)(*(int *)param_1[0x76] + 0xe0))();
          uStack_8 = (**(code **)(*(int *)param_1[0x76] + 0xdc))();
        }
        if ((int *)param_1[0x78] != (int *)0x0) {
          uVar2 = (**(code **)(*(int *)param_1[0x78] + 0xa4))();
        }
        if (((int *)param_1[0x76] != (int *)0x0) &&
           (cVar1 = (**(code **)(*(int *)param_1[0x76] + 0x14))(), cVar1 != '\0')) {
          FUN_006f093c(uStack_8,0);
        }
        if ((int *)param_1[0x7e] != (int *)0x0) {
          iVar7 = *(int *)param_1[0x7e];
          uVar4 = (**(code **)(param_1[0x71] + 0x150))();
          (**(code **)(iVar7 + 0x90))(uVar4);
          iVar7 = *(int *)param_1[0x7e];
          uVar4 = FUN_006edc7a();
          (**(code **)(iVar7 + 0x94))(uVar4);
        }
        if ((((int *)param_1[0x79] != (int *)0x0) && (param_1[0x7a] != 0)) && (piVar3 != (int *)0x0)
           ) {
          iVar7 = *(int *)param_1[0x79];
          piVar6 = (int *)param_1[0x7a];
          uVar4 = (**(code **)(*piVar3 + 0xa4))();
          uVar4 = (**(code **)(*piVar6 + 0xc0))(uVar4);
          (**(code **)(iVar7 + 0x94))(uVar4);
        }
        iVar7 = FUN_006edc7a();
        if (iVar7 == 0) {
          FUN_006ee627(param_2);
        }
        if ((int *)param_1[0x7a] != (int *)0x0) {
          (**(code **)(*(int *)param_1[0x7a] + 0x18))(param_2,param_3);
          cVar1 = (**(code **)(*(int *)param_1[0x7a] + 0xd0))();
          if (cVar1 != '\0') {
            if ((int *)param_1[0x76] != (int *)0x0) {
              (**(code **)(*(int *)param_1[0x76] + 0x4c))();
            }
            if ((int *)param_1[0x7a] != (int *)0x0) {
              (**(code **)(*(int *)param_1[0x7a] + 0x4c))();
            }
            if ((int *)param_1[0x7e] != (int *)0x0) {
              (**(code **)(*(int *)param_1[0x7e] + 0x4c))();
            }
            if ((int *)param_1[0x79] != (int *)0x0) {
              (**(code **)(*(int *)param_1[0x79] + 0x4c))();
            }
            if ((int *)param_1[0x1e] != (int *)0x0) {
              (**(code **)(*(int *)param_1[0x1e] + 0x3c))(1);
            }
          }
          cVar1 = (**(code **)(*(int *)param_1[0x7a] + 0xd4))();
          if ((((cVar1 != '\0') &&
               (((int *)param_1[0x76] == (int *)0x0 ||
                (cVar1 = (**(code **)(*(int *)param_1[0x76] + 0x44))(0), cVar1 != '\0')))) &&
              (((int *)param_1[0x78] == (int *)0x0 ||
               (cVar1 = (**(code **)(*(int *)param_1[0x78] + 0x44))(0), cVar1 != '\0')))) &&
             (((int *)param_1[0x7c] == (int *)0x0 ||
              (cVar1 = (**(code **)(*(int *)param_1[0x7c] + 0x44))(0), cVar1 != '\0')))) {
            FUN_006ed68d();
            FUN_006eef04(1);
          }
        }
        if ((int *)param_1[0x76] != (int *)0x0) {
          (**(code **)(*(int *)param_1[0x76] + 0x18))(param_2,param_3);
          cVar1 = (**(code **)(*(int *)param_1[0x76] + 200))();
          if (cVar1 != '\0') {
            uVar4 = (**(code **)(*(int *)param_1[0x76] + 0xcc))();
            if ((int *)param_1[0x7a] != (int *)0x0) {
              (**(code **)(*(int *)param_1[0x7a] + 0x3c))(uVar4);
            }
            if ((int *)param_1[0x78] != (int *)0x0) {
              (**(code **)(*(int *)param_1[0x78] + 0x3c))(uVar4);
            }
            if ((int *)param_1[0x7e] != (int *)0x0) {
              (**(code **)(*(int *)param_1[0x7e] + 0x3c))(uVar4);
            }
            if (((*(char *)(param_1[0x91] + 0x380) != '\0') &&
                (piVar3 = (int *)(**(code **)(param_1[0x71] + 0x84))(0), piVar3 != (int *)0x0)) &&
               (iVar7 = (**(code **)(*piVar3 + 0xc4))(), iVar7 != 0)) {
              piVar3 = (int *)(**(code **)(*piVar3 + 0xc4))();
              piVar3 = (int *)(**(code **)(*piVar3 + 0xc))(_DAT_00e99878);
              if (piVar3 != (int *)0x0) {
                (**(code **)(*piVar3 + 0xa0))();
              }
            }
          }
          cVar1 = (**(code **)(*(int *)param_1[0x76] + 0xc0))();
          if ((((cVar1 != '\0') || (*(char *)((int)param_1 + 0x271) != '\0')) &&
              ((uVar5 = FUN_008649c7(), (uint)param_1[0x8b] <= uVar5 &&
               (((int *)param_1[0x7a] == (int *)0x0 ||
                (cVar1 = (**(code **)(*(int *)param_1[0x7a] + 0x6c))(0), cVar1 == '\0')))))) &&
             ((((int *)param_1[0x76] == (int *)0x0 ||
               (cVar1 = (**(code **)(*(int *)param_1[0x76] + 0x6c))(0), cVar1 == '\0')) &&
              ((((int *)param_1[0x78] == (int *)0x0 ||
                (cVar1 = (**(code **)(*(int *)param_1[0x78] + 0x6c))(0), cVar1 == '\0')) &&
               ((((int *)param_1[0x7e] == (int *)0x0 ||
                 (cVar1 = (**(code **)(*(int *)param_1[0x7e] + 0x6c))(0), cVar1 == '\0')) &&
                (cVar1 = (**(code **)(param_1[0x71] + 0x2c))(), cVar1 == '\0')))))))) {
            if (((int *)param_1[0x7a] == (int *)0x0) ||
               (cVar1 = (**(code **)(*(int *)param_1[0x7a] + 0x34))(0,0), cVar1 == '\0')) {
              (**(code **)(*(int *)param_1[0x76] + 0x50))(1);
            }
            else if (((int *)param_1[0x76] == (int *)0x0) ||
                    (cVar1 = (**(code **)(*(int *)param_1[0x76] + 0x34))(0,0), cVar1 == '\0')) {
              if ((*(char *)((int)param_1 + 0x271) == '\0') &&
                 (iVar7 = (**(code **)(*(int *)param_1[0x76] + 0xe0))(), iVar7 == 1)) {
                (**(code **)(*(int *)param_1[0x76] + 0xc4))();
              }
            }
            else {
              FUN_006f093c(uStack_8,1);
              *(undefined1 *)((int)param_1 + 0x271) = 0;
            }
            FUN_006eef04(0);
          }
        }
        if ((int *)param_1[0x78] != (int *)0x0) {
          (**(code **)(*(int *)param_1[0x78] + 0x18))(param_2,param_3);
          cVar1 = (**(code **)(*(int *)param_1[0x78] + 0x94))();
          if (cVar1 != '\0') {
            FUN_006ed511(7);
          }
          uVar4 = (**(code **)(param_1[0x71] + 0x150))();
          if ((int *)param_1[0x7b] != (int *)0x0) {
            (**(code **)(*(int *)param_1[0x7b] + 0x8c))(uVar4);
          }
          if ((int *)param_1[0x7d] != (int *)0x0) {
            (**(code **)(*(int *)param_1[0x7d] + 0x94))(uVar4);
          }
          if ((int *)param_1[0x7c] != (int *)0x0) {
            (**(code **)(*(int *)param_1[0x7c] + 0x94))(uVar4);
          }
        }
        if ((int *)param_1[0x7b] != (int *)0x0) {
          (**(code **)(*(int *)param_1[0x7b] + 0x18))(param_2,param_3);
        }
        piVar3 = (int *)param_1[0x7c];
        if (piVar3 != (int *)0x0) {
          (**(code **)(*piVar3 + 0x98))(uVar2);
          (**(code **)(*(int *)param_1[0x7c] + 0x18))(param_2,param_3);
        }
        if ((int *)param_1[0x7e] != (int *)0x0) {
          (**(code **)(*(int *)param_1[0x7e] + 0x18))(param_2,param_3);
          cVar1 = (**(code **)(*(int *)param_1[0x7e] + 0x9c))();
          if ((cVar1 != '\0') && ((int *)param_1[0x79] != (int *)0x0)) {
            (**(code **)(*(int *)param_1[0x79] + 0x48))(7);
          }
        }
        if ((int *)param_1[0x7f] != (int *)0x0) {
          (**(code **)(*(int *)param_1[0x7f] + 0x18))(param_2,param_3);
        }
        if ((int *)param_1[0x79] != (int *)0x0) {
          (**(code **)(*(int *)param_1[0x79] + 0x18))(param_2,param_3);
        }
        FUN_00780e5a(param_2,param_3);
        (**(code **)(*param_1 + 0x78))();
      }
    }
    else {
      iVar7 = (**(code **)(param_1[0x71] + 0x84))(0);
      if ((((iVar7 != 0) && (piVar3 = (int *)FUN_0091caa0(), piVar3 != (int *)0x0)) &&
          (iVar7 = (**(code **)(*(int *)piVar3[9] + 0x10))(), iVar7 == _DAT_00e99668)) &&
         (piVar3 = (int *)(**(code **)(*piVar3 + 0xc))(_DAT_00e9982c), piVar3 != (int *)0x0)) {
        iVar7 = *piVar3;
        uVar4 = (**(code **)(iVar7 + 0x1bc))(param_1);
        (**(code **)(iVar7 + 0x80))(0,uVar4);
      }
      *(undefined1 *)(param_1 + 0x9c) = 0;
    }
  }
  else if ((int *)param_1[0x7b] != (int *)0x0) {
    (**(code **)(*(int *)param_1[0x7b] + 0x18))(param_2,param_3);
  }
  return;
}


