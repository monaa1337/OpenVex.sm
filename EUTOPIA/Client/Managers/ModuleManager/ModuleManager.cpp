#include "ModuleManager.h"
#include "../../Client.h"
#include "Modules/Category/Movement/Airjump.h"


void ModuleManager::init() {

	//Client
	moduleList.push_back(new Arraylist());
	moduleList.push_back(new ClickGUI());
	moduleList.push_back(new BGAnimation());
	moduleList.push_back(new CustomFont());
    moduleList.push_back(new HUD());
    moduleList.push_back(new Colors());
    moduleList.push_back(new MouseTrails());
    moduleList.push_back(new Watermark());
    moduleList.push_back(new UserInfo());
    moduleList.push_back(new Welcomer());
    moduleList.push_back(new ToggleSounds());
    moduleList.push_back(new Notifications());
    moduleList.push_back(new Editor());
    moduleList.push_back(new AirJump());


	//Test
	//moduleList.push_back(new TestModule());
	//Combat
    moduleList.push_back(new KillAura());
    moduleList.push_back(new Hitbox());
    moduleList.push_back(new DamageText());
    moduleList.push_back(new TPAura());
    moduleList.push_back(new Criticals());
    moduleList.push_back(new Reach());
	moduleList.push_back(new TriggerBot()); 
	moduleList.push_back(new AutoClicker()); 
	moduleList.push_back(new CriticalsLB()); 
    moduleList.push_back(new AboveAura());
    moduleList.push_back(new AntiHit());
    moduleList.push_back(new AutoKill());
    moduleList.push_back(new KillAuraH2());
    moduleList.push_back(new KillauraReachY());
    moduleList.push_back(new LbReachV2());
    moduleList.push_back(new LbReach());
    moduleList.push_back(new MobAura());
    moduleList.push_back(new PacketAura());
    moduleList.push_back(new AntiKA());
    moduleList.push_back(new AntiLagBack());
    moduleList.push_back(new KillAura2());
    moduleList.push_back(new CriticalsOld());
    moduleList.push_back(new KillauraReach());
    moduleList.push_back(new HookAura());
    moduleList.push_back(new PacketAuraV1());
    moduleList.push_back(new AuraV3());
	
;  	//Movement
	
;  	//Movement
    moduleList.push_back(new FlyLB());
	moduleList.push_back(new Velocity());
	moduleList.push_back(new NoSlow());
    moduleList.push_back(new Fly());
    moduleList.push_back(new Phase());
    moduleList.push_back(new AutoSneak());
    moduleList.push_back(new AutoJump());
    moduleList.push_back(new AutoSprint());
    moduleList.push_back(new Step());
    moduleList.push_back(new Jetpack());
    moduleList.push_back(new Spider());
    moduleList.push_back(new Jesus());
    moduleList.push_back(new AutoMove());
    moduleList.push_back(new ElytraFly());
    moduleList.push_back(new FastStop());
    moduleList.push_back(new NoClip());
    moduleList.push_back(new Speed());
	//Render
	moduleList.push_back(new NoRender());
    //moduleList.push_back(new Keystrokes());
    moduleList.push_back(new NameTag());
    moduleList.push_back(new NameTags());
	moduleList.push_back(new Swing());
	moduleList.push_back(new NoSwing());
	moduleList.push_back(new CustomFov());
	moduleList.push_back(new CameraTweaks());
	moduleList.push_back(new Fullbright());
	moduleList.push_back(new ChunkBorders());
	moduleList.push_back(new NoHurtCam());
	moduleList.push_back(new BlockHighlight());
	moduleList.push_back(new SetColor());
    moduleList.push_back(new CrystalChams());
    moduleList.push_back(new PortalESP());
    moduleList.push_back(new StorageESP());
    moduleList.push_back(new GlintColor());
    moduleList.push_back(new ESP());
    moduleList.push_back(new OreESP());
    moduleList.push_back(new CustomSky());
    moduleList.push_back(new Tracer());
    moduleList.push_back(new AngelWings());
    moduleList.push_back(new BreadCrumbs());
    moduleList.push_back(new ChinaHat());

    moduleList.push_back(new ViewModel());
	//Player
	moduleList.push_back(new BlockReach());
    moduleList.push_back(new Offhand());
    moduleList.push_back(new PacketMine());
    moduleList.push_back(new PopCounter());
    moduleList.push_back(new Clip());  
    moduleList.push_back(new AutoEat());  
    moduleList.push_back(new AutoArmor());
    moduleList.push_back(new ChestStealer());
    moduleList.push_back(new EnemyTP());
    moduleList.push_back(new MidClick());
    moduleList.push_back(new PlayerInfo());
    moduleList.push_back(new TargetInfo());
	


	// World
    moduleList.push_back(new TpMine());
    moduleList.push_back(new Hub());
    moduleList.push_back(new WaterTP());
    moduleList.push_back(new AutoHub());  
    moduleList.push_back(new OreMiner());  
	moduleList.push_back(new Scaffold());  
	moduleList.push_back(new AutoEZ());  
	moduleList.push_back(new NoFall());  
    moduleList.push_back(new ChestTP()); 
    moduleList.push_back(new AirPlace());
    moduleList.push_back(new AntiVoid());
    moduleList.push_back(new ItemTeleport());
    moduleList.push_back(new PlayerTP());
    moduleList.push_back(new PortalFinder());
    moduleList.push_back(new SMTeleport());
    moduleList.push_back(new SMTransfer());
    moduleList.push_back(new Spawn());
    moduleList.push_back(new StashFinder());
    moduleList.push_back(new StashTP());
    moduleList.push_back(new TestTpmine());
    moduleList.push_back(new Top());
    moduleList.push_back(new WartFinder());
	//Misc
	moduleList.push_back(new NoPacket());
    moduleList.push_back(new AntiBot());
    moduleList.push_back(new Timer());
    moduleList.push_back(new Twerk());
    moduleList.push_back(new Disabler());
    moduleList.push_back(new PlayerJoin());
    moduleList.push_back(new Spammer());
    moduleList.push_back(new ModWarning());
    moduleList.push_back(new DeviceSpoofer());
    moduleList.push_back(new DisablerNew());
    moduleList.push_back(new PacketCounter());
    moduleList.push_back(new Timer2());
    moduleList.push_back(new FixDesync());
   
    moduleList.push_back(new Chat());
	std::sort(moduleList.begin(), moduleList.end(), [](Module* lhs, Module* rhs) {
		return lhs->getModuleName() < rhs->getModuleName();
		});
	getModule<ClickGUI>()->InitClickGUI();
	getModule<Arraylist>()->setEnabled(true);
	getModule<MouseTrails>()->setEnabled(true);
	getModule<Watermark>()->setEnabled(true);
	getModule<Welcomer>()->setEnabled(true);
	getModule<ToggleSounds>()->setEnabled(true);



}

void ModuleManager::shutdown() {
	for (auto& mod : moduleList) {
		mod->setEnabled(false);
	}
	for (auto& mod : moduleList) {
		delete mod;
		mod = nullptr;
	}
	moduleList.clear();
}

void ModuleManager::onKeyUpdate(int key, bool isDown) {
	if (!Client::isInitialized())
		return;

	for (auto& mod : moduleList) {
		mod->onKeyUpdate(key, isDown);
	}
}

void ModuleManager::onClientTick() {
	if (!Client::isInitialized())
		return;

	for (auto& mod : moduleList) {
		if (mod->isEnabled() || mod->runOnBackground()) {
			mod->onClientTick();
		}
	}
}

void ModuleManager::onNormalTick(LocalPlayer* localPlayer) {
	if (!Client::isInitialized())
		return;

	for (auto& mod : moduleList) {
		if (mod->isEnabled() || mod->runOnBackground()) {
			mod->onNormalTick(localPlayer);
		}
	}
}

void ModuleManager::onLevelTick(Level* level) {
	if (!Client::isInitialized())
		return;

	for (auto& mod : moduleList) {
		if (mod->isEnabled() || mod->runOnBackground()) {
			mod->onLevelTick(level);
		}
	}
}

void ModuleManager::onUpdateRotation(LocalPlayer* localPlayer) {
	if (!Client::isInitialized())
		return;

	for (auto& mod : moduleList) {
		if (mod->isEnabled() || mod->runOnBackground()) {
			mod->onUpdateRotation(localPlayer);
		}
	}
}

void ModuleManager::onSendPacket(Packet* packet) {
	if (!Client::isInitialized())
		return;

	for (auto& mod : moduleList) {
		if (mod->isEnabled() || mod->runOnBackground()) {
			mod->onSendPacket(packet);
		}
	}

	if (auto* disabler = getModule<Disabler>(); disabler && disabler->isEnabled()) {
		disabler->onPostSendPacket(packet);
	}
}

void ModuleManager::onReceivePacket(Packet* packet,bool* cancel) {
    if(!Client::isInitialized())
        return;

    for(auto& mod : moduleList) {
        if(mod->isEnabled() || mod->runOnBackground()) {
            mod->onReceivePacket(packet, cancel);
        }
    }
}



void ModuleManager::onRenderActorBefore(Actor* actor,Vec3<float>* camera,Vec3<float>* pos) {
    if(!Client::isInitialized())
        return;

    for(auto& mod : moduleList) {
        if(mod->isEnabled() || mod->runOnBackground()) {
            mod->onRenderActorBefore(actor,camera,pos);
        }
    }
}
void ModuleManager::onRenderActorAfter(Actor* actor) {
    if(!Client::isInitialized())
        return;

    for(auto& mod : moduleList) {
        if(mod->isEnabled() || mod->runOnBackground()) {
            mod->onRenderActorAfter(actor);
        }
    }
}

void ModuleManager::onChestScreen(ContainerScreenController* csc) {
    if(!Client::isInitialized())
        return;

    for(auto& mod : moduleList) {
        if(mod->isEnabled() || mod->runOnBackground()) {
            mod->onChestScreen(csc);
        }
    }
}

void ModuleManager::onD2DRender() {
    if(!Client::isInitialized())
        return;

    for(auto& mod : moduleList) {
        if(mod->isEnabled() || mod->runOnBackground()) {
            mod->onD2DRender();
        }
    }
}

void ModuleManager::onMCRender(MinecraftUIRenderContext* renderCtx) {
	if (!Client::isInitialized())
		return;

	for (auto& mod : moduleList) {
		if (mod->isEnabled() || mod->runOnBackground()) {
			mod->onMCRender(renderCtx);
		}
	}
}

void ModuleManager::onLevelRender() {
	if (!Client::isInitialized())
		return;

	for (auto& mod : moduleList) {
		if (mod->isEnabled() || mod->runOnBackground()) {
			mod->onLevelRender();
		}
	}
}

void ModuleManager::onLoadConfig(void* conf) {
	if (!Client::isInitialized())
		return;

	for (auto& mod : moduleList) {
		mod->onLoadConfig(conf);
	}
}

void ModuleManager::onSaveConfig(void* conf) {
	if (!Client::isInitialized())
		return;

	for (auto& mod : moduleList) {
		mod->onSaveConfig(conf);
	}
}