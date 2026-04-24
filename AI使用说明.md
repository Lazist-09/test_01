AI使用说明

本项目代码均使用AIAgent生成。项目代码是AI生成后人工审查后进行微量修改完成。编译器配置独立完成。

此外，因为考核时间与学校期中周重合，完成度可能不是很高。见谅。

提示词如下：

---

## 主提示词

```
请为我创建一个基于Unreal Engine 5.7的第三人称3D冒险游戏，使用C++开发，项目命名为test_01。

### 核心玩法机制

1. **基础移动系统**
   - 使用Enhanced Input System配置WASD移动和空格跳跃
   - 摄像机使用SpringArm和Camera组件平滑跟随角色
   - 第三人称视角，角色模型使用UE5 Mannequin

2. **核心机制：吸附与变身**
   - 场景中有可交互物体"冰箱"，角色靠近时按E触发交互
   - 角色有血量、受到伤害、死亡逻辑
   - 交互后角色自动"吸附"到冰箱表面（播放吸附动画并位移）
   - 吸附完成后角色变身为"技能形态"（更换骨骼网格体）
   - 冰箱为一次性使用，变身后自我销毁
   - 角色掉落虚空则死亡，回到重生点

3. **技能形态能力**
   - 变身后角色移动速度降低（400 vs 普通600）
   - 技能形态下按鼠标左键发射"可乐罐"物理抛射物
   - 可乐罐有抛物线轨迹，碰到墙壁/地面会反弹
   - 可乐罐停止运动5秒后自动销毁

4. **可乐罐战斗系统**
   - 可乐罐对敌人造成50点伤害
   - 可乐罐对可破坏物体（木箱）造成破坏或物理击飞
   - 爆炸范围200，有物理冲击力
   - 只对敌人和可破坏物体造成伤害，对地形只反弹

5. **可破坏物体系统**
   - 木箱实现IDamageableObject接口
   - 被可乐罐命中后播放破坏效果并应用物理冲击力
   - 使用物理模拟实现击飞效果

6. **敌人系统**
   - 基础敌人类有血量、受到伤害、死亡逻辑
   - 敌人在玩家靠近后前往触碰玩家，若与玩家碰撞，对玩家造成伤害
   - 敌人有AI控制，掉落虚空死亡
   - 敌人死亡后，播放死亡动画并销毁角色

### 技术实现要求

1. **代码架构**
   - 使用C++实现核心逻辑，蓝图仅用于配置
   - 组件化设计：AdsorptionComponent、TransformationComponent
   - 接口设计：IDamageableObject用于可破坏物体

2. **输入系统**
   - Enhanced Input System（IA_Move、IA_Look、IA_Jump、IA_Fire、IA_Interact）
   - Input Mapping Context配置WASD、鼠标、空格、E键、左键

3. **物理与碰撞**
   - 可乐罐使用ProjectileMovementComponent
   - 碰撞配置：对敌人/可破坏物Overlap，对世界Static Block
   - 物理反弹：Bounciness = 0.3, Friction = 0.2

4. **日志系统**
   - 实现AdventureLog工具类，支持分类日志输出
   - 关键流程添加日志：交互、变身、发射、命中等

5. **游戏模式**
   - 使用计时器记录游戏进行时间
   - 角色碰到终点时结束游戏，显示游戏时间
   - 游戏各处有多个重生点，玩家可以重生到上一个发生碰撞的重生点

### 文件结构

```
Source/test_01/
├── Characters/
│   ├── AdventureCharacter.h/cpp      # 玩家角色（移动、变身、发射）
│   └── AdventureCharacter.h中的枚举ECharacterState
├── Components/
│   ├── AdsorptionComponent.h/cpp     # 吸附逻辑
│   └── TransformationComponent.h/cpp # 变身逻辑
├── Interactables/
│   ├── BaseInteractable.h/cpp        # 可交互物体基类
│   └── Refrigerator.h/cpp            # 冰箱实现
├── Projectiles/
│   └── ColaCanProjectile.h/cpp       # 可乐罐抛射物
├── Destructibles/
│   ├── IDamageableObject.h           # 可破坏接口
│   └── DestructibleBox.h/cpp         # 木箱实现
├── Enemies/
│   ├── BaseEnemy.h/cpp               # 敌人基类
│   └── TargetDummy.h/cpp             # 靶子实现（可选，用于测试）
├── Game/
│   ├── AdventureGameMode.h/cpp       # 游戏模式
│   └── AdventurePlayerController.h/cpp # 玩家控制器
└── Utils/
    └── AdventureLog.h/cpp            # 日志工具
```

### 蓝图配置要求

1. **BP_AdventureCharacter**
   - 设置NormalMesh和SkillFormMesh
   - 设置ColaCanClass为BP_ColaCanProjectile
   - 设置ProjectileSpawnOffset = (100, 0, 50)

2. **BP_ColaCanProjectile**
   - CanMesh使用圆柱体，缩放(0.1, 0.1, 0.2)
   - Config: InitialSpeed=2000, Damage=50, LifeSpan=5
   - bExplodeOnImpact = true

3. **BP_Refrigerator**
   - 设置ActiveMaterial（发光）和InactiveMaterial（灰色）
   - AdsorptionDuration = 2.0秒
   - bAutoTransformOnComplete = true

4. **BP_DestructibleBox**
   - 使用BoxCollision作为根组件
   - 添加StaticMesh组件（立方体）
   - 实现IDamageableObject接口
   - 启用物理模拟

5. **BP_BaseEnemy**（敌人）
   - 设置SkeletalMesh（如UE5 Mannequin）
   - 设置CapsuleComponent大小适配模型
   - 启用AI控制（AutoPossessAI = PlacedInWorldOrSpawned）
   - 配置AI行为树和黑板

6. **输入配置**
   - IMC_Default: WASD移动、鼠标视角、空格跳跃、E交互、左键发射
   - 在BP_AdventureCharacter的PossessedBy中添加IMC

### 关键代码逻辑

**AdventureCharacter::FireColaCan()**
```cpp
- 检查当前状态为SkillForm
- 检查冷却时间（FireCooldown = 0.5）
- 在角色前方生成ColaCanProjectile
- 调用Projectile->FireInDirection(GetActorForwardVector())
```

**ColaCanProjectile::OnHit()**
```cpp
- 检查命中目标类型
- 如果是敌人或可破坏物体 → 调用Explode()造成伤害
- 如果是地形 → 让ProjectileMovement处理反弹（不爆炸）
```

**ColaCanProjectile::Tick()**
```cpp
- 检查当前速度
- 速度<10时开始StopTime计时
- StopTime>=5秒时Destroy()
```

**Refrigerator::OnInteractionCompleted()**
```cpp
- 触发吸附组件StartAdsorption()
- 播放开门动画
```

**AdsorptionComponent::CompleteAdsorption()**
```cpp
- 调用Character->TransformToSkillForm()
- Destroy(CurrentTarget) // 销毁冰箱
```

**BaseEnemy::Tick()**（AI行为）
```cpp
- 检测玩家距离
- 如果玩家在检测范围内 → 移动到玩家位置
- 如果与玩家碰撞 → 对玩家造成伤害
- 如果掉落虚空（Z < -1000）→ 死亡
```

**AdventureGameMode::Tick()**（计时器）
```cpp
- 累加游戏时间
- 检查角色是否碰到终点
- 如果碰到终点 → 显示游戏时间并结束游戏
```

### 调试与测试

1. 添加详细日志输出到关键流程
2. 使用DrawDebugLine显示交互检测射线
3. 在编辑器中测试每个功能模块
4. 确保Live Coding关闭以避免编译问题

### 注意事项

1. 可乐罐速度在FireInDirection中设置，不是在BeginPlay
2. 敌人需要AI控制器，靶子不需要（AutoPossessAI = Disabled）
3. 冰箱是一次性使用，不需要冷却系统
4. 使用ECC_PhysicsBody作为可乐罐碰撞类型
5. Config属性在构造函数中可能未初始化，在BeginPlay中使用
6. 敌人AI需要配置导航网格（NavMesh）才能正常移动
7. 重生点使用Actor标签或自定义Actor类实现
```

---

## 项目信息

- **引擎版本**: Unreal Engine 5.7
- **开发语言**: C++（核心逻辑）+ 蓝图（配置）
- **输入系统**: Enhanced Input
- **物理**: 内置物理引擎
- **项目类型**: 第三人称3D冒险游戏
- **核心玩法**: 吸附变身 + 物理射击 + AI敌人

---


