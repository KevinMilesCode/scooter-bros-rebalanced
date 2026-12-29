#pragma once

#include <algorithm>
#include <cstdint>
#include <iterator>
#include "dealer_loyalty.h"

namespace dealer {

struct Listing {
    uint64_t model;
    const char* category;
    const char* section;
    int price; // unmodified stock value for verification and repairs
    int memberPrice=0;
    // Locked cars display the eventual member total. The buyer must
    // qualify before entering checkout. Never apply the discount twice.
    constexpr int total(bool premium=false)const{
        if(memberPrice)return memberPrice;
        return premium?int((int64_t(price)*(100-carma::discount)+50)/100):price;
    }
};

// Base model BUY amounts measured on title build 1.0.2.1.
// Civilian registrations only. Some blocked commercial models also have shop costs.
// Alphabetical categories and sections, then final price and display name.
inline constexpr Listing stock[] = {
    {0xD9B8ECE077B55D68ULL, "Compacts", "City", 5500}, // '92 Willard Grouse
    {0x2C2AED8CDC208C27ULL, "Compacts", "City", 11000}, // '85 Dinka Blista
    {0x1A57DBC37E9F7092ULL, "Compacts", "City", 11500}, // BF Greta
    {0xE72C86983FEF4C16ULL, "Compacts", "City", 19000}, // Vapid Lowline
    {0x81C17FD1616D25F4ULL, "Compacts", "City", 21000}, // Declasse Akane

    {0x6CA96923A869BA29ULL, "Coupes", "Classic", 13000}, // '93 Dundreary Arcturus
    {0xD8AD81C94214C243ULL, "Coupes", "Classic", 14500}, // Fathom FR36
    {0x4C4015FEB328AF2CULL, "Coupes", "Classic", 19000}, // '85 Karin Futo
    {0xFD7543F31248CA3AULL, "Coupes", "Classic", 25500}, // '82 Imponte Ruiner
    {0xEBFC100021CE01E2ULL, "Coupes", "Classic", 55000}, // '90 Willard Lasso
    {0x460AE9E4BC7992D1ULL, "Coupes", "Luxury", 24000}, // Ubermacht APOC
    {0xD97CB42A0C5CC67DULL, "Coupes", "Luxury", 255000}, // Ascot Paragon
    {0xE35F4C932B2E9C3FULL, "Coupes", "Luxury", 265000}, // Buckingham Windsor Drop
    {0x2334AD44ED971FF4ULL, "Coupes", "Luxury", 270000}, // Benefactor Schutzen
    {0xF213540D1A44A7F7ULL, "Coupes", "Sport", 17000}, // Maibatsu Penumbra
    {0xAB82B7E169E2278EULL, "Coupes", "Sport", 27000}, // '97 Maibatsu Penumbra FF
    {0xCAD62DB35E82D608ULL, "Coupes", "Sport", 59000}, // Emperor Vectre
    {0x23C17EE8ED35894AULL, "Coupes", "Sport", 74500}, // Obey 8F Drafter
    {0x321B763D05866BADULL, "Coupes", "Sport", 92000}, // Ubermacht Cypher

    {0x9E726DFFC8D22DECULL, "Motorcycles", "Cruisers", 24500}, // Western Sovereign 107
    {0x94A0AD092C470C9DULL, "Motorcycles", "Cruisers", 28000}, // LCC Avarus
    {0xA31EFFE428B7274CULL, "Motorcycles", "Cruisers", 37000}, // Western Nightblade
    {0xABC6A0AF403D7B74ULL, "Motorcycles", "Cruisers", 50000}, // Western Zombie Bobber
    {0xC63881012176A9D4ULL, "Motorcycles", "Dirt and Dual-Sport", 9500}, // '72 Dinka Enduro
    {0x502184DCCEADEC47ULL, "Motorcycles", "Dirt and Dual-Sport", 10700}, // Maibatsu Manchez
    {0x10D323D555AC74DBULL, "Motorcycles", "Dirt and Dual-Sport", 15800}, // Maibatsu Sanchez
    {0x87B6C9B709DD0B2FULL, "Motorcycles", "Dirt and Dual-Sport", 16900}, // Principe Esskey
    {0x0664E3ECEF2012C2ULL, "Motorcycles", "Dirt and Dual-Sport", 37500}, // '72 Western Cliffhanger
    {0xA4E829B7E368EF47ULL, "Motorcycles", "Scooters", 6800}, // Nagasaki Nimbe
    {0x5CC62112F58B4E42ULL, "Motorcycles", "Scooters", 8900}, // Taci Ragno
    {0xC7F646CD87F9A2F4ULL, "Motorcycles", "Street and Sport", 17700}, // Ubermacht FCR 1000
    {0x3E6C5CF47EB6609DULL, "Motorcycles", "Street and Sport", 21500}, // Principe Lectro
    {0xBBE573F0B7DA49A8ULL, "Motorcycles", "Street and Sport", 25000}, // Dinka Double-T
    {0x736D06980A834213ULL, "Motorcycles", "Street and Sport", 35000}, // Nagasaki Carbon RS
    {0x303FCE14BF767611ULL, "Motorcycles", "Street and Sport", 36500}, // Principe Alvino V1
    {0x074C429DDE950BC5ULL, "Motorcycles", "Street and Sport", 42000}, // Nagasaki SFB 1000

    {0x3FF96578A9E94CCEULL, "Muscle", "Classic", 19500}, // '77 Albany Manana
    {0x4D2A4F546914F0A4ULL, "Muscle", "Classic", 24000}, // '74 Declasse Vamos
    {0x3A3B70BC9FAEDEE9ULL, "Muscle", "Classic", 25000}, // '67 Declasse Yosemite
    {0x5C47104599AA0B25ULL, "Muscle", "Classic", 27500}, // '65 Vapid Dominator
    {0x606B327520962239ULL, "Muscle", "Classic", 32750}, // '78 Declasse Tulip M-100
    {0x5E9E7A5F19DC7A1AULL, "Muscle", "Classic", 37500}, // '65 Albany Buccaneer
    {0x3D45E1E69EC09232ULL, "Muscle", "Classic", 37500}, // '72 Declasse Tulip
    {0x0BF60E4074345147ULL, "Muscle", "Classic", 39500}, // '72 Declasse Picador
    {0x48AE8B3AD2BCF538ULL, "Muscle", "Classic", 42500}, // '68 Classique Stallion
    {0x7D409A35DAD5745BULL, "Muscle", "Classic", 47500}, // '77 Imponte Phoenix
    {0xC5101D817A676095ULL, "Muscle", "Classic", 70000}, // '56 Vapid Slamvan
    {0x6B51DDE796318472ULL, "Muscle", "Classic", 71000}, // '65 Dundreary Chino
    {0xD15B07BA93B816BDULL, "Muscle", "Classic", 86500}, // '50 Albany Hermes
    {0xE0E74980BEB45423ULL, "Muscle", "Classic", 87000}, // '59 Albany Devanity
    {0x2F81C06CC0A606B0ULL, "Muscle", "Classic", 87500}, // '32 Vapid Hustler
    {0x89A0FB6C8537830EULL, "Muscle", "Classic", 95000}, // '69 Bravado Gauntlet Custom
    {0x01A1AE9AB2380F78ULL, "Muscle", "Modern", 39500}, // Vapid Dominator
    {0x72D7BF7ED381CA0CULL, "Muscle", "Modern", 43000}, // Vapid Dominator GT
    {0xC9B18CF6B7CCF553ULL, "Muscle", "Modern", 45000}, // Vapid Dominator ASP
    {0x1E4C5B339626C217ULL, "Muscle", "Modern", 135000}, // Bravado Gauntlet Hellfire
    {0x30034415462A23E1ULL, "Muscle", "Modern", 149000}, // Declasse Vigero ZX Convertible

    {0xB74B3DC9EF39491EULL, "Pickups", "Classic", 13500}, // '81 Declasse Walton
    {0xFDC2384703533C75ULL, "Pickups", "Classic", 19000}, // '86 Declasse Rancher
    {0x896C98E9E590C2EBULL, "Pickups", "Classic", 23000}, // Declasse Yosemite 1500
    {0x65A46D35B8A9CFADULL, "Pickups", "Classic", 26000}, // '70 Vapid Ganado
    {0xE6D023B848F1A02CULL, "Pickups", "Classic", 27000}, // '84 Karin Rebel
    {0x5003005B5D442414ULL, "Pickups", "Classic", 29000}, // '84 Declasse Bobcat XL
    {0x9F29DF31FB88898FULL, "Pickups", "Classic", 29500}, // '95 Bravado Bison 900
    {0x272CFEA2B47C0A26ULL, "Pickups", "Classic", 30000}, // '70 Vapid Reclaimer
    {0xB9B9435DF4F32CE5ULL, "Pickups", "Classic", 59000}, // '55 Declasse Bobcat 500
    {0x8F3AF4A6D6096AE5ULL, "Pickups", "Heavy Duty", 54000}, // Bravado Bison 3800
    {0x5414B212485DF7C9ULL, "Pickups", "Heavy Duty", 59000}, // Vapid Sandking XL
    {0x0BC314DB3E5FF14FULL, "Pickups", "Heavy Duty", 84000}, // Vapid Sandking XT
    {0xDEAC79748CD8CB2CULL, "Pickups", "Heavy Duty", 165000}, // Karin Contender
    {0xF8725D4D916C3935ULL, "Pickups", "Standard", 21500}, // Vapid Montagne Pickup
    {0x090032E09079F6FEULL, "Pickups", "Standard", 33000}, // Bravado Bison 1800
    {0x81BDC927EE9C8D03ULL, "Pickups", "Standard", 36000}, // Bravado Bison
    {0x2C53994D504CB073ULL, "Pickups", "Standard", 43000}, // Vapid Reclaimer
    {0x1798B68C10F9C5D6ULL, "Pickups", "Standard", 45000}, // Vapid Riata
    {0x72FF33CB56CBAFCBULL, "Pickups", "Standard", 74000}, // Vapid Caracara 4x4

    {0x72373068D9E0599EULL, "Sedans", "Classic", 13500}, // '98 Vapid Stanier
    {0x263BED25BE0A4AFAULL, "Sedans", "Classic", 14000}, // '80 Declasse Impaler
    {0xBF0A70C52349C98FULL, "Sedans", "Classic", 14500}, // Vapid Stanier G2
    {0xA8F68CE7E46E0D83ULL, "Sedans", "Classic", 21500}, // '95 Declasse Impaler SZ
    {0x8DB3B5E206EACA67ULL, "Sedans", "Classic", 22500}, // '85 Albany Emperor
    {0xB30F87FE30CA5AC0ULL, "Sedans", "Classic", 28500}, // Transient
    {0x78BDE0055076A5DEULL, "Sedans", "Classic", 29500}, // '85 Schyster Woodland
    {0xB0BE6E84D970FC62ULL, "Sedans", "Classic", 42000}, // '71 Declasse Parkland
    {0x4491DD0C59FF2889ULL, "Sedans", "Classic", 62000}, // '61 Sirius Sungrazer
    {0x096412BE222F408BULL, "Sedans", "Luxury", 12500}, // '98 Karin Feroci
    {0x3907B800D6180FB1ULL, "Sedans", "Luxury", 21500}, // Schyster PMP 700
    {0x973E6181F0D879DDULL, "Sedans", "Luxury", 30500}, // Obey Tailgater S
    {0xDA58F0E6EFC40711ULL, "Sedans", "Luxury", 34500}, // Obey Animus
    {0x503D4B6178ED53FFULL, "Sedans", "Luxury", 42500}, // Benefactor Schafter V12
    {0xFC18BB001EEEAB2FULL, "Sedans", "Luxury", 48500}, // Benefactor Schafter S
    {0xFD47A5EC186F2E11ULL, "Sedans", "Luxury", 59000}, // Albany V-STR
    {0xF2126B1FE8E6E83CULL, "Sedans", "Luxury", 110000}, // Coil Raiden
    {0x910B1F8191B0BE04ULL, "Sedans", "Luxury", 142000}, // Ocelot Jugular
    {0x17E47FD641C94862ULL, "Sedans", "Sport", 21500}, // Emperor Sultan
    {0x4A107770FE63D53AULL, "Sedans", "Sport", 32000}, // '07 Bravado Buffalo
    {0x006FB8715D528CAEULL, "Sedans", "Sport", 45000}, // '19 Bravado Buffalo
    {0x370BE17E0B6B7ED5ULL, "Sedans", "Sport", 46500}, // Dinka Sugoi
    {0x3E06C57806FDECD2ULL, "Sedans", "Standard", 6500}, // Karin Asterope GZ
    {0xF2AE22B4FF884488ULL, "Sedans", "Standard", 8500}, // Bravado Bogan
    {0x334A71C4C0F2E29EULL, "Sedans", "Standard", 9000}, // Albany Primo
    {0xF859BABFBA9680C7ULL, "Sedans", "Standard", 11000}, // Karin Intruder
    {0x08B52B6B0C6D8F2CULL, "Sedans", "Standard", 16000}, // Dinka Chavos XS
    {0xD955DFF62D34D472ULL, "Sedans", "Standard", 21500}, // '20 Declasse Impaler

    {0x4956E53AFB9AE09AULL, "Sports Cars", "Classic", 24000}, // '85 Ubermacht Sentinel
    {0xD71B36A1BD18A62CULL, "Sports Cars", "Classic", 165000}, // '64 Invetero Coquette
    {0x7BC49229355A3150ULL, "Sports Cars", "Classic", 179000}, // '64 Declasse Mamba GT
    {0xD13C87879EDBAE35ULL, "Sports Cars", "Classic", 370000}, // '88 Pfister Comet
    {0xEAAF21F38026627DULL, "Sports Cars", "Modern", 96000}, // Invetero Coquette
    {0xE37CF089BDAFE9F0ULL, "Sports Cars", "Modern", 97000}, // Pfister Neon
    {0x4892BE1F9E76DE37ULL, "Sports Cars", "Modern", 98000}, // Bravado Banshee
    {0x96F79E5E3405B7E9ULL, "Sports Cars", "Modern", 125000}, // Invetero Coquette D10
    {0xAB50F48174204E80ULL, "Sports Cars", "Modern", 132000}, // Grotti Carbonizzare
    {0x45F41128D3E3CCE2ULL, "Sports Cars", "Modern", 178000}, // Pfister Growler
    {0xF061C09618DF81F2ULL, "Sports Cars", "Modern", 250000}, // Pfister Comet S2

    {0xA7F6AF9F0637077CULL, "Supercars", "Classic", 310000}, // '95 Grotti Cheetah
    {0x541613F9417C82BAULL, "Supercars", "Classic", 390000}, // '96 Pegassi Infernus
    {0xC5DFEB180225A12AULL, "Supercars", "Modern", 550000}, // Pegassi Tempesta
    {0xFC18EF4CCE88602DULL, "Supercars", "Modern", 625000}, // Grotti Itali RSX
    {0xB6D4DCD1E5ACCBE0ULL, "Supercars", "Modern", 750000}, // Pegassi Vitello
    {0x9132B1FA6B156C7CULL, "Supercars", "Modern", 1395000}, // Progen Emerus
    {0x53A3F4AE497E0C3BULL, "Supercars", "Modern", 1650000}, // Piccia Furia
    {0xE2DB600C92AC9F01ULL, "Supercars", "Modern", 2495000,1800000}, // Granforma Zorrusso
    {0x98616824B640027AULL, "Supercars", "Modern", 3000000,1950000}, // Truffade Thrax

    {0xAC66DA55BED1EB5FULL, "SUVs", "Luxury", 40000}, // Gallivanter Baller
    {0x233129AD7F008CCFULL, "SUVs", "Luxury", 62000}, // Pfister Astron
    {0x4BAA0F622BBAB2ADULL, "SUVs", "Luxury", 64000}, // Benefactor XLS
    {0x98DF87F7F6F8963DULL, "SUVs", "Luxury", 76500}, // Ubermacht Rebla GTS
    {0x2E0B7176D1978A5CULL, "SUVs", "Luxury", 83000}, // Benefactor Dubsta
    {0x40992EE4E6B8203DULL, "SUVs", "Luxury", 104000}, // Gallivanter Baller ST-D
    {0xE10EC77986103679ULL, "SUVs", "Luxury", 130000}, // Albany Cavalcade XL
    {0xA01897A6CC17886AULL, "SUVs", "Luxury", 195000}, // Pegassi Toros
    {0xDFEDAFE6AF0544CAULL, "SUVs", "Luxury", 395000}, // Buckingham Jubilee
    {0xFDF0D712CD97F52CULL, "SUVs", "Off-Road", 17500}, // '95 Annis Hellion
    {0xAEBBE86DFF3FAC68ULL, "SUVs", "Off-Road", 31500}, // '82 Canis Crawler
    {0xBFB1B6CF400D352AULL, "SUVs", "Off-Road", 32000}, // Canis Mesa
    {0x42DC813EB4C33611ULL, "SUVs", "Off-Road", 89000}, // Canis Kamacho
    {0xF6A2671DB763F034ULL, "SUVs", "Standard", 10500}, // Karin Allander
    {0xAB8A9425D879B1C4ULL, "SUVs", "Standard", 10500}, // Vapid Montagne
    {0xA50F1E0137DD851FULL, "SUVs", "Standard", 13500}, // Vapid Montagne XL
    {0x109C27150483CB0FULL, "SUVs", "Standard", 16000}, // Bravado Dorado
    {0x1226EFAFEE3CCE80ULL, "SUVs", "Standard", 25500}, // Declasse Granger
    {0xEAA63C6E490A96D5ULL, "SUVs", "Standard", 32500}, // Declasse Granger 3600LX
    {0x96CED66C211414EDULL, "SUVs", "Standard", 32500}, // Vapid Aleutian
    {0x879E06ECBD2569E2ULL, "SUVs", "Standard", 58000}, // Bravado Gresley XT
    {0x0969E976D376E60BULL, "SUVs", "Standard", 62000}, // Dundreary Landstalker XL

    {0xF1F7FF01F23FE089ULL, "Vans", "Cargo", 9950}, // Vapid Rumpo
    {0x9694FFEC76339500ULL, "Vans", "Cargo", 21500}, // '74 Bravado Youga
    {0xFBE64412FD712CE6ULL, "Vans", "Cargo", 26900}, // Vapid Speedo
    {0x72B512241F9BB986ULL, "Vans", "Cargo", 29000}, // Vapid Shifter
    {0x6D2E53BDC0867BE1ULL, "Vans", "Cargo", 32000}, // '98 Declasse Burrito
    {0x96E180FBD7265F71ULL, "Vans", "Cargo", 42500}, // '79 Bravado Youga XL
    {0xAFB9906D03F76A66ULL, "Vans", "Passenger", 26000}, // Bravado Sojourn
    {0xBCAF15C845737BDDULL, "Vans", "Passenger", 39500}, // Karin Vivanite
};

inline const Listing* listing(uint64_t model) {
    for (const auto& entry : stock) {
        if (entry.model == model) return &entry;
    }
    return nullptr;
}

inline const char* garageName(uint32_t property) {
    switch (property) {
        case 0x1d2920c4u: return "Bonita Court Garage";
        case 0x25797657u: return "Atlantic Court Garage";
        case 0x3ce76600u: return "Mitchel Auto Center";
        case 0x4035403bu: return "Vela Rota Drive Garage";
        case 0x4b6dc92fu: return "Store n' Bolt";
        case 0x7223969au: return "Wyatt Motors";
        case 0x846ae545u: return "Persistence Road Garage";
        case 0xd11302f8u: return "7th Avenue Garage";
        default: return nullptr;
    }
}

// Base spec items for motor vehicles with a measured registration quote
// that are suitable for road traffic, including models outside retail stock.
inline constexpr uint32_t roadItems[] = {
    0x00a63ca2u, // Maibatsu Manchez
    0x00f409e4u, // '80 Interstate Yankee
    0x025f4e84u, // Obey 8F Drafter
    0x0569912bu, // Principe Esskey
    0x05c8a166u, // Vapid Shifter
    0x07935274u, // '67 Declasse Yosemite
    0x0846f0b1u, // Principe Lectro
    0x0881c14eu, // Nagasaki SFB 1000
    0x08e9d604u, // Dinka Verus
    0x0969402au, // Vapid Shuttle
    0x09f8d750u, // '50 Albany Hermes
    0x0cfea779u, // Vapid Dominator GT
    0x0d49a96au, // Vapid Marshall
    0x0d9c71b0u, // Albany V-STR
    0x0e4b5625u, // Mer-Can Outlaw
    0x0f4f6452u, // '98 Karin Feroci
    0x1020a4ccu, // '72 Dinka Enduro
    0x1339d759u, // '79 Bravado Youga XL
    0x14e2857bu, // Transient
    0x15affb9du, // Cartright Hauler
    0x190a0949u, // Bravado Bison 3800
    0x1a92cce7u, // Brute Taco Van
    0x1c50690bu, // BF Greta
    0x1d4e18e2u, // Brute Rental Bus
    0x207709b7u, // Emperor Sultan
    0x228f88c8u, // Ubermacht FCR 1000
    0x25ac4b59u, // Vapid Reclaimer
    0x294d2b94u, // Karin Allander
    0x29975587u, // '88 Pfister Comet
    0x29b6c8bcu, // Karin Intruder
    0x2c4d4706u, // Declasse Vigero ZX Convertible
    0x2c9fe006u, // Pfister Comet S2
    0x2ce8c1e0u, // '20 Declasse Impaler
    0x2d22fa8du, // '95 Bravado Bison 900
    0x2e990e83u, // Interstate Ambulance
    0x2f6febe0u, // Pulsebike
    0x2fd02b02u, // Taci Ragno
    0x30261540u, // Pegassi Tempesta
    0x30291860u, // Benefactor Spritz
    0x308367b5u, // Benefactor Schafter S
    0x318d0040u, // Albany Primo
    0x31cd4fafu, // Truffade Thrax
    0x3262a68du, // Gallivanter Baller ST-D
    0x332ff6e4u, // Vapid Aleutian
    0x34f0c579u, // Bravado Bogan
    0x35aa3a7cu, // '64 Invetero Coquette
    0x381809f8u, // '55 Vapid Stanier
    0x383e3797u, // Pegassi Toros
    0x38b94886u, // Invetero Coquette
    0x3a96d083u, // '97 Maibatsu Penumbra FF
    0x3c1d32dau, // '99 Interstate Stockade
    0x3d3fa7d9u, // '72 Declasse Picador
    0x3e9b1465u, // Vapid Montagne XL
    0x3eeb5437u, // '81 Declasse Walton
    0x3fb92c59u, // '70 Vapid Reclaimer
    0x3fd018f2u, // '68 Classique Stallion
    0x4004ce02u, // JoBuilt MB2-10
    0x4135760fu, // '72 Schyster Deviant
    0x417b2ee2u, // '82 Imponte Ruiner
    0x421e1234u, // MTL Packer
    0x42a39b7au, // Karin Vivanite
    0x43e58e02u, // Cartright Biff
    0x451f9125u, // '80 Declasse Impaler
    0x459ed3d6u, // Vapid Guardian TX2
    0x4aa25307u, // Western Zombie Bobber
    0x4f026032u, // '83 Willard Moocher
    0x5151e9ddu, // Declasse D7700
    0x51957fdfu, // Pfister Astron
    0x5323c3a3u, // Emperor Vectre
    0x53700765u, // Canis Kamacho
    0x542676c6u, // '90 Willard Lasso
    0x55ca9055u, // Schyster PMP 700
    0x57884951u, // '84 Karin Rebel
    0x57f26216u, // Vapid Lowline
    0x5bab7d3fu, // Buckingham Windsor Drop
    0x5c6db91fu, // '73 Injection
    0x5d8d764du, // Obey Tailgater S
    0x5f9464cau, // Buckingham Jubilee
    0x616aad01u, // '85 Dinka Blista
    0x629d02ccu, // '64 Declasse Mamba GT
    0x62c87711u, // '97 Interstate Benson
    0x65132744u, // '56 Vapid Slamvan
    0x65c5392bu, // '93 Dundreary Arcturus
    0x661952a8u, // Maibatsu Mule
    0x667e1ad0u, // Albany Cavalcade XL
    0x66a60ae5u, // Bravado Banshee
    0x689e38fbu, // Gallivanter Baller
    0x69f6929eu, // '78 Declasse Tulip M-100
    0x6be1fc10u, // Whiffler Airport Bus
    0x6cce2d16u, // Bravado Dorado
    0x6f41c811u, // Ubermacht APOC
    0x6f433a91u, // '77 Imponte Phoenix
    0x70b62180u, // Ubermacht Cypher
    0x742044f6u, // '55 Declasse Bobcat 500
    0x75c79da4u, // '61 Sirius Sungrazer
    0x7632b9c2u, // '07 Bravado Buffalo
    0x772f2378u, // Vapid Speedo
    0x77ff1497u, // Western Nightblade
    0x7a068821u, // Piccia Furia
    0x7a0c9e46u, // '65 Dundreary Chino
    0x7a190fe3u, // Whiffler Bus
    0x7a64f672u, // '74 Bravado Youga
    0x7ba67316u, // Reynolds Kit Car
    0x82b26445u, // Obey Animus
    0x83e6fb1eu, // Declasse Akane
    0x850eb5a6u, // '92 Willard Grouse
    0x857d2c7cu, // Whiffler Dashound
    0x85d66b73u, // Benefactor Schafter V12
    0x866fc728u, // '95 Declasse Impaler SZ
    0x87a27c3bu, // Dinka Chavos XS
    0x89218095u, // '70 Vapid Riata
    0x893f984bu, // Vapid Dominator
    0x89d63c9bu, // Vapid Dominator ASP
    0x8a88cb61u, // Vapid Riata
    0x8b205d2bu, // Mer-Can Blast
    0x8c1c772fu, // '67 Dominator Buggy
    0x8e8123fau, // Fathom FR36
    0x8f56a9b6u, // '95 Bravado Bison
    0x909c7668u, // Nagasaki Street Blazer
    0x91bd3041u, // Maibatsu Penumbra
    0x91cbddaau, // Declasse Granger 3600LX
    0x92ed7092u, // Progen Emerus
    0x9414ceb9u, // Vapid Caracara 4x4
    0x94b0054au, // Coil Raiden
    0x981cf7eau, // Bravado Gauntlet Hellfire
    0x98653eb9u, // '71 Declasse Parkland
    0x99ba31c6u, // Vapid Rumpo
    0x99d65c7au, // Canis Mesa
    0x9a481610u, // Nagasaki Nimbe
    0x9b4bfea3u, // '95 Willard Trotter
    0x9f3dee85u, // '85 Karin Futo
    0xa0abd19cu, // Nagasaki Carbon RS
    0xa2b0b1d7u, // Ocelot Jugular
    0xa2e8ff9eu, // '92 Mammoth Patriot
    0xa4c91100u, // '85 Schyster Woodland
    0xa4dbfa98u, // Bravado Sojourn
    0xa6818353u, // '19 Bravado Buffalo
    0xa710eae3u, // '78 Osprey Journey
    0xa87a2b1du, // JoBuilt Rubble
    0xaa3b9841u, // '85 Albany Emperor
    0xaf9d338fu, // Ubermacht Rebla GTS
    0xb11851f8u, // Declasse Granger
    0xb1377cd4u, // '69 Bravado Gauntlet Custom
    0xb355e4a7u, // '95 Annis Hellion
    0xb3b4bc71u, // Declasse Yosemite 1500
    0xb4421473u, // Benefactor XLS
    0xb4b2c12fu, // Principe Alvino V1
    0xb52a3f73u, // '67 Transgressor
    0xb53451e9u, // '84 Declasse Bobcat XL
    0xb5434732u, // Vapid Montagne Pickup
    0xb6d96b85u, // MTL Pumper
    0xb96caceau, // Ascot Paragon
    0xbaa20821u, // Benefactor Schutzen
    0xbb31b336u, // Vapid Sandking XT
    0xbb488490u, // Maibatsu Sanchez
    0xbcacc6fbu, // Dundreary Landstalker XL
    0xc0b7755bu, // Brute Boxville
    0xc79273dfu, // Karin Contender
    0xc806c320u, // '98 Vapid Stanier
    0xca1cb05du, // '32 Vapid Hustler
    0xcac34113u, // Karin Asterope GZ
    0xcb65c5c9u, // Bravado Swamp Blaster
    0xcc038c12u, // '82 Canis Crawler
    0xcda6a1a1u, // '98 Declasse Burrito
    0xce469824u, // '77 BF Bandito
    0xd29f94cdu, // Bravado Bison
    0xd44cf553u, // '86 Declasse Rancher
    0xd496e859u, // Pfister Neon
    0xd5270ea7u, // '81 JoBuilt Phantom Custom
    0xd5f56270u, // '70 Vapid Ganado
    0xdd757aa7u, // HVY Wastelander
    0xdeb9baa9u, // '96 Pegassi Infernus
    0xe0a7310bu, // Declasse Ambulance
    0xe318f7dfu, // '95 Grotti Cheetah
    0xe373055eu, // '65 Vapid Dominator
    0xe41b75b3u, // Grotti Itali RSX
    0xe74ad09bu, // '77 Albany Manana
    0xe7812671u, // '85 Ubermacht Sentinel
    0xe7f24dfcu, // Invetero Coquette D10
    0xe8162fa5u, // Bravado Bison 1800
    0xea61b00bu, // Granforma Zorrusso
    0xed00efbau, // '72 Western Cliffhanger
    0xeef17f72u, // Grotti Carbonizzare
    0xef4e56bdu, // Vapid Sandking XL
    0xf0ed4bfcu, // Dinka Sugoi
    0xf44e8ee3u, // LCC Avarus
    0xf522d8d0u, // Vapid Montagne
    0xf55b5ea0u, // Maibatsu Iota
    0xf578f9d4u, // Benefactor Dubsta
    0xf58270e3u, // '65 Albany Buccaneer
    0xf703a778u, // Western Sovereign 107
    0xf856efdbu, // '90 Annis Elegy
    0xfa83b7dau, // '59 Albany Devanity
    0xfb64cd11u, // Dinka Double-T
    0xfb7f4f4bu, // Bravado Gresley XT
    0xfc30a2a8u, // Vapid Stanier G2
    0xfc4e8c1au, // Pegassi Vitello
    0xfd5f2fcbu, // Pfister Growler
    0xff4fb00au, // '74 Declasse Vamos
    0xff93b502u, // '72 Declasse Tulip
};

inline bool road(uint32_t item) {
    return std::binary_search(std::begin(roadItems), std::end(roadItems), item);
}

} // namespace dealer
