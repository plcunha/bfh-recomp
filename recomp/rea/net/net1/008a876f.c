// 008a876f FUN_008a876f [[008a876f, 008a8fed]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_008a876f(undefined4 param_1)

{
  bool bVar1;
  char cVar2;
  undefined1 uVar3;
  int iVar4;
  char *pcVar5;
  int *piVar6;
  int *piVar7;
  undefined4 uVar8;
  float *pfVar9;
  uint *puVar10;
  uint uVar11;
  undefined4 *puVar12;
  undefined *puVar13;
  undefined8 uVar14;
  double dVar15;
  undefined1 *puVar16;
  undefined1 auStack_124 [156];
  undefined1 auStack_88 [28];
  float fStack_6c;
  undefined4 uStack_68;
  undefined4 auStack_64 [4];
  undefined1 uStack_54;
  undefined4 uStack_50;
  undefined4 uStack_4c;
  undefined1 auStack_48 [4];
  undefined4 ***apppuStack_44 [5];
  uint uStack_30;
  undefined1 auStack_2c [36];
  uint uStack_8;
  
  uStack_8 = DAT_01135bd0 ^ (uint)&stack0xfffffffc;
  fStack_6c = 0.0;
  if (DAT_0116e390 == (int *)0x0) goto LAB_008a8fe1;
  DAT_011fc238 = 0;
  iVar4 = _stricmp(param_1);
  if (iVar4 == 0) {
    uStack_68 = (int *)((uint)uStack_68 & 0xffffff);
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
    pcVar5 = (char *)(**(code **)(*DAT_011df15c + 0x50))(auStack_48,(int)&uStack_68 + 3);
    uVar11 = (uint)(*pcVar5 != '\0');
    __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
    iVar4 = (**(code **)(*DAT_0116e390 + 0xc))(_DAT_00d3a704);
    if (iVar4 != 0) {
      uVar11 = 0;
    }
    puVar13 = &UNK_00e87f30;
LAB_008a8811:
    sprintf(&DAT_011fc238,puVar13,uVar11);
  }
  else {
    iVar4 = _stricmp(param_1);
    if (iVar4 == 0) {
      cVar2 = FUN_004643d7();
      uVar11 = (uint)(cVar2 != '\0');
      iVar4 = (**(code **)(*DAT_0116e390 + 0xc))();
      if (iVar4 != 0) {
        uVar11 = 0;
      }
      puVar13 = &UNK_00e87f44;
      goto LAB_008a8811;
    }
    iVar4 = _stricmp(param_1);
    if (iVar4 == 0) {
      iVar4 = (**(code **)(*DAT_0116e390 + 0xf4))();
LAB_008a887a:
      if (*(uint *)(iVar4 + 0x18) < 0x10) {
        iVar4 = iVar4 + 4;
      }
      else {
        iVar4 = *(int *)(iVar4 + 4);
      }
LAB_008a8888:
      uVar14 = CONCAT44(0xff,iVar4);
LAB_008a8fcc:
      strncpy(&DAT_011fc238,uVar14);
      goto LAB_008a8fd6;
    }
    iVar4 = _stricmp(param_1);
    if (iVar4 == 0) {
      piVar6 = (int *)(**(code **)(*DAT_0116e390 + 0xc))();
      uStack_68 = (int *)(**(code **)(*DAT_0116e390 + 0xc))(_DAT_00d3a704);
      if (piVar6 != (int *)0x0) {
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        cVar2 = (**(code **)(*piVar6 + 0x3c))();
        if (cVar2 == '\0') {
LAB_008a88f4:
          __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
          goto LAB_008a8fe1;
        }
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e87f5c);
        piVar7 = (int *)(**(code **)(*DAT_011df160 + 0x48))(auStack_48);
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        if ((piVar7 == (int *)0x0) || (cVar2 = (**(code **)(*piVar7 + 0x90))(), cVar2 == '\0')) {
          iVar4 = (**(code **)(*piVar6 + 0x80))(auStack_88);
          if (*(uint *)(iVar4 + 0x18) < 0x10) {
            iVar4 = iVar4 + 4;
          }
          else {
            iVar4 = *(int *)(iVar4 + 4);
          }
          strncpy(&DAT_011fc238,iVar4,0xff);
          __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        }
        else {
          piVar6 = (int *)FUN_008b0ef5();
          piVar6 = (int *)(**(code **)(*piVar6 + 0x34))();
          if ((piVar6 == (int *)0x0) ||
             (piVar6 = (int *)(**(code **)(*piVar6 + 0x24))(), piVar6 == (int *)0x0))
          goto LAB_008a88f4;
          piVar6 = (int *)(**(code **)(*piVar6 + 0x5c))();
          iVar4 = (**(code **)(*piVar6 + 0x20))();
          FUN_008c00fa(auStack_2c,0x20);
          sprintf(&DAT_011fc238,&UNK_00e87f64,auStack_2c,*(undefined2 *)(iVar4 + 8));
        }
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
      }
      piVar6 = uStack_68;
      if (uStack_68 != (int *)0x0) {
        __0__basic_stringstream_DU__char_traits_D_std__V__allocator_D_2__std__QAE_H_Z(3,1);
        uVar8 = (**(code **)(*piVar6 + 0x104))(auStack_88,&uStack_68);
        ____6DU__char_traits_D_std__V__allocator_D_1__std__YAAAV__basic_ostream_DU__char_traits_D_std___0_AAV10_ABV__basic_string_DU__char_traits_D_std__V__allocator_D_2__0__Z
                  (auStack_124,uVar8);
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        _str___basic_stringstream_DU__char_traits_D_std__V__allocator_D_2__std__QBE_AV__basic_string_DU__char_traits_D_std__V__allocator_D_2__2_XZ
                  (auStack_48);
        if (uStack_30 < 0x10) {
          apppuStack_44[0] = apppuStack_44;
        }
        strncpy(&DAT_011fc238,apppuStack_44[0],0xff);
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        ___D__basic_stringstream_DU__char_traits_D_std__V__allocator_D_2__std__QAEXXZ();
      }
    }
    else {
      iVar4 = _stricmp(param_1);
      if (iVar4 == 0) {
        __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
        piVar6 = (int *)(**(code **)(*DAT_011df160 + 0x48))(auStack_48);
        __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        if ((piVar6 == (int *)0x0) || (cVar2 = (**(code **)(*piVar6 + 0x90))(), cVar2 == '\0')) {
          (**(code **)(*DAT_0116e390 + 0xc))(_DAT_00d3a704);
          piVar6 = (int *)(**(code **)(*DAT_0116e390 + 0xc))(_DAT_00d3a708);
          if (piVar6 == (int *)0x0) {
            if (*(uint *)(_DAT_01174d94 + 0x34) < 0x10) {
              iVar4 = _DAT_01174d94 + 0x20;
            }
            else {
              iVar4 = *(int *)(_DAT_01174d94 + 0x20);
            }
            goto LAB_008a8888;
          }
          puVar16 = auStack_88;
          iVar4 = (**(code **)(*piVar6 + 0x80))();
          if (*(uint *)(iVar4 + 0x18) < 0x10) {
            iVar4 = iVar4 + 4;
          }
          else {
            iVar4 = *(int *)(iVar4 + 4);
          }
          uVar14 = CONCAT44(puVar16,0xff);
LAB_008a8b56:
          strncpy(&DAT_011fc238,iVar4,uVar14);
LAB_008a8f46:
          __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
        }
        else {
          piVar6 = (int *)FUN_008b0ef5();
          piVar6 = (int *)(**(code **)(*piVar6 + 0x34))();
          if ((piVar6 == (int *)0x0) ||
             (piVar6 = (int *)(**(code **)(*piVar6 + 0x24))(), piVar6 == (int *)0x0))
          goto LAB_008a8fe1;
          piVar6 = (int *)(**(code **)(*piVar6 + 0x5c))();
          iVar4 = (**(code **)(*piVar6 + 0x20))();
          FUN_008c00fa(auStack_2c,0x20);
          dVar15 = (double)(ulonglong)CONCAT24(*(undefined2 *)(iVar4 + 8),auStack_2c);
          puVar13 = &UNK_00e87f80;
LAB_008a8dc1:
          sprintf(&DAT_011fc238,puVar13,dVar15);
        }
      }
      else {
        iVar4 = _stricmp(param_1);
        if (iVar4 == 0) {
          piVar6 = (int *)(**(code **)(*DAT_011fd0b4 + 0x30))();
          if (piVar6 != (int *)0x0) {
            iVar4 = (**(code **)(*piVar6 + 0x20))();
            goto LAB_008a887a;
          }
          __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
          __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e87f98);
          iVar4 = (**(code **)(*DAT_011df15c + 0x40))(auStack_48,auStack_64);
          if (*(uint *)(iVar4 + 0x18) < 0x10) {
            iVar4 = iVar4 + 4;
          }
          else {
            iVar4 = *(int *)(iVar4 + 4);
          }
          strncpy(&DAT_011fc238,iVar4,0xff);
          __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
          goto LAB_008a8f46;
        }
        iVar4 = _stricmp(param_1);
        if (iVar4 == 0) {
          piVar6 = (int *)(**(code **)(*DAT_011fd0b4 + 0x30))();
          if (piVar6 != (int *)0x0) {
            uVar11 = (**(code **)(*piVar6 + 0x108))();
            puVar13 = &UNK_00e87fb0;
            goto LAB_008a8811;
          }
        }
        else {
          iVar4 = _stricmp(param_1);
          if (iVar4 != 0) {
            iVar4 = _strnicmp(param_1);
            if (iVar4 == 0) {
              puVar12 = auStack_64;
              for (iVar4 = 7; iVar4 != 0; iVar4 = iVar4 + -1) {
                *puVar12 = 0;
                puVar12 = puVar12 + 1;
              }
              uStack_54 = 0x10;
              uStack_4c = 0;
              uStack_50 = 0;
              __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
              __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
              iVar4 = FUN_00831948(0);
              if ((iVar4 == 0) && (cVar2 = FUN_008315da(), cVar2 != '\0')) {
                bVar1 = true;
              }
              else {
                bVar1 = false;
              }
              __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
              if (bVar1) {
                if (uStack_30 < 0x10) {
                  apppuStack_44[0] = apppuStack_44;
                }
                strncpy(&DAT_011fc238,apppuStack_44[0],0x100);
                DAT_011fc337 = 0;
              }
              else {
                DAT_011fc238 = 0;
              }
              goto LAB_008a8f46;
            }
            __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
            cVar2 = (**(code **)(*DAT_011df15c + 0x28))(auStack_88);
            uStack_68._3_1_ = cVar2;
            __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
            if (uStack_68._3_1_ != '\0') {
              uStack_68 = (int *)0x0;
              __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(param_1);
              pfVar9 = (float *)(**(code **)(*DAT_011df15c + 0x20))(auStack_88,&uStack_68);
              fStack_6c = *pfVar9;
              __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
              dVar15 = (double)fStack_6c;
              puVar13 = &UNK_00e87fd0;
              goto LAB_008a8dc1;
            }
            __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(param_1);
            uVar3 = (**(code **)(*DAT_011df15c + 0x18))(auStack_88);
            uStack_68 = (int *)CONCAT13(uVar3,(undefined3)uStack_68);
            __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
            if (uStack_68._3_1_ == '\0') {
              __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(param_1);
              uVar3 = (**(code **)(*DAT_011df15c + 0x38))(auStack_88);
              uStack_68 = (int *)CONCAT13(uVar3,(undefined3)uStack_68);
              __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
              if (uStack_68._3_1_ == '\0') {
                __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(param_1);
                uVar3 = (**(code **)(*DAT_011df15c + 0x48))(auStack_88);
                uStack_68 = (int *)CONCAT13(uVar3,(undefined3)uStack_68);
                __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
                if (uStack_68._3_1_ != '\0') {
                  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z
                            (&UNK_00e87de2);
                  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(param_1)
                  ;
                  uVar8 = (**(code **)(*DAT_011df15c + 0x40))(auStack_88,auStack_64);
                  __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_ABV01__Z
                            (uVar8);
                  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
                  __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
                  if (uStack_30 < 0x10) {
                    apppuStack_44[0] = apppuStack_44;
                  }
                  strncpy(&DAT_011fc238,apppuStack_44[0],0xff);
                  goto LAB_008a8f46;
                }
                __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(param_1);
                uVar3 = (**(code **)(*DAT_011df15c + 0x58))(auStack_88);
                uStack_68 = (int *)CONCAT13(uVar3,(undefined3)uStack_68);
                __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
                if (uStack_68._3_1_ == '\0') goto LAB_008a8fd6;
                uStack_68 = (int *)((uint)uStack_68 & 0xffffff);
                __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z();
                pcVar5 = (char *)(**(code **)(*DAT_011df15c + 0x50))(auStack_88,(int)&uStack_68 + 3)
                ;
                cVar2 = *pcVar5;
                __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
                if (cVar2 == '\0') {
                  uVar14 = 0x200e87fe0;
                }
                else {
                  uVar14 = 0x200e87fdc;
                }
                goto LAB_008a8fcc;
              }
              fStack_6c = 0.0;
              __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(param_1);
              puVar10 = (uint *)(**(code **)(*DAT_011df15c + 0x30))(auStack_88,&fStack_6c);
              uVar11 = *puVar10;
              __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
              puVar13 = &UNK_00e87fd8;
            }
            else {
              fStack_6c = 0.0;
              __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(param_1);
              puVar10 = (uint *)(**(code **)(*DAT_011df15c + 0x10))(auStack_88,&fStack_6c);
              uVar11 = *puVar10;
              __1__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_XZ();
              puVar13 = &UNK_00e87fd4;
            }
            goto LAB_008a8811;
          }
          piVar6 = (int *)(**(code **)(*DAT_0116e390 + 0xc))();
          if (piVar6 != (int *)0x0) {
            puVar16 = auStack_88;
            iVar4 = (**(code **)(*piVar6 + 0x108))();
            if (*(uint *)(iVar4 + 0x18) < 0x10) {
              iVar4 = iVar4 + 4;
            }
            else {
              iVar4 = *(int *)(iVar4 + 4);
            }
            uVar14 = CONCAT44(puVar16,0x100);
            goto LAB_008a8b56;
          }
        }
        DAT_011fc238 = 0;
      }
    }
  }
LAB_008a8fd6:
  DAT_011fc337 = 0;
LAB_008a8fe1:
  FUN_008adf18();
  return;
}


