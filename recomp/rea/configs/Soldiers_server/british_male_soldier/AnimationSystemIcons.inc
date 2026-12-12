
rem *** Animations ***

animationSystem.createAnimation Objects/soldiers/british_male_soldier/Animations/Common/BMS_UIPose_Default.baf
animationSystem.createAnimation Objects/soldiers/british_male_soldier/Animations/Common/BMS_UIPose_Hands.baf

rem *** Bundles ***

animationSystem.createBundle default
animationBundle.addAnimation Objects/soldiers/british_male_soldier/Animations/Common/BMS_UIPose_Default.baf

animationSystem.createBundle hands
animationBundle.addAnimation Objects/soldiers/british_male_soldier/Animations/Common/BMS_UIPose_Hands.baf

rem *** Triggers ***

animationSystem.createTrigger MovementTrigger stand_idle
animationTrigger.addBundle default
animationTrigger.addBundle hands

animationSystem.createTrigger Trigger stand
animationTrigger.fadeInTime 0.3
animationTrigger.addChild stand_idle

animationSystem.createTrigger PoseTrigger pose
animationTrigger.addChild stand

animationSystem.createTrigger PoseTrigger pose
animationTrigger.addChild stand

animationSystem.createTrigger Trigger root
animationTrigger.addChild pose

animationSystem.createTrigger Trigger completeTree
animationTrigger.addChild root
