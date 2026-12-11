#include "Core/BushidoGameplayTags.h"

namespace BushidoTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Standing, "State.Standing", "Lutador em pe");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Stunned, "State.Stunned", "Atordoado: nao pode agir");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_KnockedDown, "State.KnockedDown", "Derrubado por golpe");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Guard_High, "State.Guard.High", "Guarda alta (protege a cabeca)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Guard_Low, "State.Guard.Low", "Guarda baixa (protege o corpo)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Ground_Downed, "State.Ground.Downed", "Oponente caido: permite tiro de meta e pisao");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_TurtlePosition, "State.TurtlePosition", "Quatro apoios");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Exhausted, "State.Exhausted", "Sem gas: stamina zerada");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_KnockedOut, "State.KnockedOut", "Nocauteado: luta encerrada");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_GetUp_Rising, "State.GetUp.Rising", "Levantando: saiu do chao, nao golpeia nem defende");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_RoundBreak, "State.RoundBreak", "Intervalo/fim de luta: nao golpeia nem anda");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_AgainstRopes, "State.AgainstRopes", "Encostado nas cordas (elas cedem e empurram de volta)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_GetUp_Unsteady, "State.GetUp.Unsteady", "Em pe instavel depois de levantar: anda devagar");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_Punch_Jab, "Ability.Strike.Punch.Jab", "Jab");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_Punch_Cross, "Ability.Strike.Punch.Cross", "Direto de tras");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_Kick_Body, "Ability.Strike.Kick.Body", "Chute no corpo");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_Kick_Leg, "Ability.Strike.Kick.Leg", "Chute na perna");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_Knee, "Ability.Strike.Knee", "Joelhada");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_SoccerKick, "Ability.Strike.SoccerKick", "Tiro de meta");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_Stomp, "Ability.Strike.Stomp", "Pisao");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Defense_Upkick, "Ability.Defense.Upkick", "Pedalada de baixo");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_Punch_Hook, "Ability.Strike.Punch.Hook", "Gancho de esquerda");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_Punch_Uppercut, "Ability.Strike.Punch.Uppercut", "Uppercut de direita");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_Elbow, "Ability.Strike.Elbow", "Cotovelada");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_Kick_High, "Ability.Strike.Kick.High", "Chute alto na cabeca");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Strike_GroundPunch, "Ability.Strike.GroundPunch", "Soco de cima no caido");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Region_Head, "Damage.Region.Head", "Dano na cabeca");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Region_Body, "Damage.Region.Body", "Dano no corpo");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Region_Leg, "Damage.Region.Leg", "Dano na perna");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Window_Active, "Window.Active", "Frames ativos do golpe");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Window_Vulnerable, "Window.Vulnerable", "Frames vulneraveis");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Window_Recovery, "Window.Recovery", "Frames de recuperacao");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Stamina, "SetByCaller.Stamina", "Magnitude de stamina passada pelo chamador");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Damage, "SetByCaller.Damage", "Dano passado pelo chamador");
}
