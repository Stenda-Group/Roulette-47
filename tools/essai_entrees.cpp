// Essai hors du jeu : l'entrée tirée appartient à la mission (TirerPreparation).
//
//   EssaiEntrees.exe
//
// L'Île Ambrose, telle que la page de préparation de « La mutinerie » la
// listait le 30/11/2026 : les cinq entrées de « Des ombres dans l'eau »
// (STARTING_LOCATION_ROCKY_…) et celles de la mutinerie (…_GROG_…). Le contrat
// de la mutinerie n'autorise que deux entrées (Contract.Data.Entrances). La
// roulette avait imposé ROCKY_WATERVILLAGE : la mission ne se chargeait plus
// (« Cannot load session »).

#include <iostream>
#include <random>
#include <set>
#include <string>

#include "Contrat.h"
#include "Menus.h"

namespace {
    SEntree Entree(const std::string& p_Id, const std::string& p_IdJeu) {
        SEntree e;
        e.m_Id = p_Id;
        e.m_IdJeu = p_IdJeu;
        e.m_Nom = p_IdJeu;
        e.m_EnCostume = true;
        e.m_ArmePermise = true;
        e.m_Equipements = 2;
        return e;
    }
}

int main() {
    int s_Erreurs = 0, s_Controles = 0;
    const auto Verifier = [&](const std::string& p_Nom, bool p_Ok) {
        ++s_Controles;
        if (!p_Ok) ++s_Erreurs;
        std::cout << (p_Ok ? "ok      " : "ERREUR  ") << p_Nom << "\n";
    };

    // Identifiants : ceux du contrat pour les deux autorisées, des repères pour les autres.
    const std::string c_GrogA = "5fe7be68-33b1-4202-9aca-bf911da8ab8e", c_GrogB = "99dfde36-6a50-41fb-a22e-b4f6ba555d46";
    std::vector<SEntree> s_Ambrose = {
        Entree("r1", "STARTING_LOCATION_ROCKY_WATERVILLAGE"), Entree("r2", "STARTING_LOCATION_ROCKY_SOCIALHUB"),
        Entree("r3", "STARTING_LOCATION_ROCKY_SHRINE"), Entree("r4", "STARTING_LOCATION_ROCKY_PIRATECAMP"),
        Entree("r5", "STARTING_LOCATION_ROCKY_MILITIACAMP"), Entree(c_GrogA, "STARTING_LOCATION_GROG_ALTERNATIVE"),
        Entree("g2", "STARTING_LOCATION_GROG_ALTERNATIVE_RAMBUTAN_LEVEL2"), Entree(c_GrogB, "STARTING_LOCATION_GROG_DEFAULT"),
        Entree("r6", "STARTING_LOCATION_ROCKY_DEFAULT"),
    };

    const auto Tirer = [&](SPlanification p, EMode m, int n) {
        std::set<std::string> s_Vues;
        STirage t;
        for (int i = 0; i < n; ++i) {
            std::mt19937 h(i);
            s_Vues.insert(TirerPreparation(p, {}, t, m, h, {}).m_Entree.m_IdJeu);
        }
        return s_Vues;
    };

    for (const EMode m : { EMode::Freestyle, EMode::Assassin }) {
        const std::string s_Mode = m == EMode::Freestyle ? " (freestyle)" : " (assassin)";

        SPlanification s_Mutinerie;
        s_Mutinerie.m_Lieu = "LOCATION_ROCKY_GROG";
        s_Mutinerie.m_Entrees = s_Ambrose;
        s_Mutinerie.m_EntreesPermises = { c_GrogA, c_GrogB };
        const auto a = Tirer(s_Mutinerie, m, 60);
        Verifier("mutinerie : seulement les entrées du contrat" + s_Mode,
                 !a.empty() && std::ranges::all_of(a, [](const std::string& x) {
                     return x == "STARTING_LOCATION_GROG_ALTERNATIVE" || x == "STARTING_LOCATION_GROG_DEFAULT"; }));

        s_Mutinerie.m_EntreesPermises.clear();
        const auto b = Tirer(s_Mutinerie, m, 60);
        Verifier("mutinerie sans liste : par le nom GROG" + s_Mode,
                 !b.empty() && std::ranges::all_of(b, [](const std::string& x) { return x.find("_GROG_") != std::string::npos; }));

        SPlanification s_Ombres;
        s_Ombres.m_Lieu = "LOCATION_ROCKY_DUGONG";
        s_Ombres.m_Entrees = s_Ambrose;
        const auto c = Tirer(s_Ombres, m, 60);
        Verifier("ombres dans l'eau : jamais une entrée de la mutinerie" + s_Mode,
                 !c.empty() && std::ranges::none_of(c, [](const std::string& x) { return x.find("_GROG_") != std::string::npos; }));

        SPlanification s_Aucune;
        s_Aucune.m_Lieu = "LOCATION_ROCKY_GROG";
        s_Aucune.m_Entrees = { Entree("r1", "STARTING_LOCATION_ROCKY_WATERVILLAGE") };
        s_Aucune.m_EntreesPermises = { c_GrogA, c_GrogB };
        const auto d = Tirer(s_Aucune, m, 5);
        Verifier("aucune entrée permise débloquée : rien d'imposé" + s_Mode, d.size() == 1 && d.begin()->empty());
    }

    // Une mission spéciale (« La mutinerie ») ne déclare aucune difficulté : la
    // roulette ne doit pas en ajouter (le jeu ne la chargeait plus).
    {
        nlohmann::json s_Speciale = { { "EnableSaving", true } };
        ReglerContrat(s_Speciale, EMode::Assassin);
        Verifier("mission spéciale : aucune difficulté ajoutée", !s_Speciale.contains("GameDifficulties"));

        nlohmann::json s_Normale = { { "GameDifficulties", nlohmann::json::parse(R"([
            { "Bricks": ["easy.brick"], "Difficulty": "easy" }, { "Bricks": [], "Difficulty": "normal" },
            { "Bricks": ["hard.brick"], "Difficulty": "hard" }])") } };
        ReglerContrat(s_Normale, EMode::Assassin);
        Verifier("mission ordinaire : Professionnel seul", s_Normale["GameDifficulties"].size() == 1 &&
                 s_Normale["GameDifficulties"][0]["Difficulty"] == "normal");
    }

    // « L'étreinte du serpent » (Santa Fortuna) : une cible à tuer et des
    // documents à ramasser. Les documents avaient été tirés comme cible (30/11/2026).
    {
        const auto s_Objectifs = nlohmann::json::parse(R"([
            { "Id": "a", "Primary": true, "SuccessEvent": { "EventName": "Kill", "EventValues": { "RepositoryId": "1E8BBF5A-0000-0000-0000-000000000001" } } },
            { "Id": "b", "Category": "primary", "ObjectiveType": "custom", "Type": "statemachine",
              "Definition": { "Context": { "Targets": ["e5bde241-0000-0000-0000-000000000002"] },
                              "States": { "Start": { "ItemPickedUp": { "Transition": "Success" } } } } },
            { "Id": "c", "Category": "primary", "ObjectiveType": "setpiece", "Type": "statemachine",
              "Definition": { "Context": { "Targets": ["5651198f-0000-0000-0000-000000000003"] },
                              "States": { "Start": { "Soders_Dead": [{ "Transition": "Success" }] } } } },
            { "Id": "d", "Category": "primary", "ObjectiveType": "setpiece", "Type": "statemachine",
              "Definition": { "Context": { "Targets": ["00000000-0000-0000-0000-000000000004"] },
                              "States": { "Start": { "LaptopHacked": { "Transition": "Success" } } } } },
            { "Id": "e", "Category": "primary", "ObjectiveType": "custom", "Type": "statemachine",
              "Definition": { "Context": { "Targets": ["00000000-0000-0000-0000-000000000005"] },
                              "States": { "Start": { "Pacify": [], "Target1Killed": { "Transition": "Success" } } } } }
        ])");
        const auto s_Cibles = CiblesDesObjectifs(s_Objectifs);
        const auto A = [&](const std::string& p_Id) { return std::ranges::find(s_Cibles, p_Id) != s_Cibles.end(); };
        Verifier("serpent : Reddington est une cible", A("1e8bbf5a-0000-0000-0000-000000000001"));
        Verifier("serpent : les documents n'en sont pas", !A("e5bde241-0000-0000-0000-000000000002"));
        Verifier("Hokkaido : Soders reste une cible (Soders_Dead)", A("5651198f-0000-0000-0000-000000000003"));
        Verifier("ordinateur piraté : pas une cible", !A("00000000-0000-0000-0000-000000000004"));
        Verifier("escalade « Target1Killed » : une cible", A("00000000-0000-0000-0000-000000000005"));
        Verifier("serpent : trois cibles en tout", s_Cibles.size() == 3);

        // destinations.json écrit avant la v0.26 : les documents y sont encore
        // dans « cibles » (« Une maison sur le sable », vu en jeu le 30/11/2026).
        nlohmann::json s_Cache = nlohmann::json::array();
        s_Cache.push_back({ { "id", "LOCATION_PARENT_MARRAKECH" }, { "missions", nlohmann::json::array() } });
        s_Cache[0]["missions"].push_back({ { "id", "m1" }, { "titre", "Une maison sur le sable" },
            { "cibles", { "1e8bbf5a-0000-0000-0000-000000000001", "e5bde241-0000-0000-0000-000000000002" } },
            { "brut", { { "UserCentricContract", { { "Contract", { { "Data", { { "Objectives", s_Objectifs } } } } } } } } } });
        const auto s_Relues = DestinationsDepuisJson(s_Cache);
        const auto& s_Recalc = s_Relues.at(0).m_Missions.at(0).m_Cibles;
        Verifier("cache d'avant la v0.26 : documents retirés à la lecture",
                 s_Recalc.size() == 3 && std::ranges::find(s_Recalc, "e5bde241-0000-0000-0000-000000000002") == s_Recalc.end());
    }

    // Dubaï : le départ en parachute (tutoriel de l'appareil photo) n'est
    // jamais tiré quand une autre entrée convient (v0.27, signalé sur Nexus).
    {
        std::vector<SEntree> s_Dubai = {
            Entree("bc531204-8e82-4550-b2a7-829b047dc6cc", "STARTING_LOCATION_GOLDEN_GECKO_OUTSIDE_DEFAULT_COMMENTARY"),
            Entree("a4e53696-94ca-4eeb-8e82-e235c212897f", "STARTING_LOCATION_GOLDEN_GECKO_INSIDE_DEFAULT"),
        };
        for (const EMode m : { EMode::Freestyle, EMode::Assassin, EMode::Puriste }) {
            SPlanification p;
            p.m_Lieu = "LOCATION_GOLDEN_GECKO";
            p.m_Entrees = s_Dubai;
            const auto v = Tirer(p, m, 60);
            Verifier("Dubaï : jamais le départ en parachute s'il y a une autre entrée (mode " + std::to_string(static_cast<int>(m)) + ")",
                     v.size() == 1 && *v.begin() == "STARTING_LOCATION_GOLDEN_GECKO_INSIDE_DEFAULT");
        }
        Verifier("Dubaï : le départ en parachute est scénarisé", EntreeScenarisee("STARTING_LOCATION_GOLDEN_GECKO_OUTSIDE_DEFAULT") &&
                 EntreeScenarisee("STARTING_LOCATION_GOLDEN_GECKO_OUTSIDE_DEFAULT_COMMENTARY") && !EntreeScenarisee("STARTING_LOCATION_GOLDEN_GECKO_INSIDE_DEFAULT"));

        // Seul départ possible : l'équipement reste au jeu.
        SPreparation s_Libre;
        s_Libre.m_Entree.m_Id = "bc531204-8e82-4550-b2a7-829b047dc6cc";
        s_Libre.m_Entree.m_IdJeu = "STARTING_LOCATION_GOLDEN_GECKO_OUTSIDE_DEFAULT_COMMENTARY";
        s_Libre.m_EquipementLibre = true;
        nlohmann::json s_Contrat = { { "Data", nlohmann::json::object() } };
        AjouterEquipementObligatoire(s_Contrat, s_Libre);
        Verifier("départ scénarisé : pas d'équipement obligatoire, entrée imposée",
                 !s_Contrat["Data"].contains("MandatoryLoadout") && s_Contrat["Data"]["Entrances"].size() == 1);
        nlohmann::json s_Page = { { "data", { { "LoadoutItemsData", { { "Items", nlohmann::json::array({ 1, 2 }) } } }, { "LoadoutData", nlohmann::json::array({
            { { "SlotName", "concealedweapon" }, { "Recommended", { { "item", 1 } } } } }) } } } };
        const auto s_Avant = s_Page;
        bool s_Absent = false;
        ImposerEmplacement(s_Page, s_Libre, s_Absent, true);
        ImposerPlanification(s_Page, s_Libre, true);
        Verifier("départ scénarisé : listes et équipement recommandé du jeu intacts", s_Page == s_Avant);
    }

    std::cout << s_Controles << " contrôles, " << s_Erreurs << " erreur(s).\n";
    std::cout << (s_Erreurs == 0 ? "Tout est bon.\n" : "À REPRENDRE.\n");
    return s_Erreurs == 0 ? 0 : 1;
}
