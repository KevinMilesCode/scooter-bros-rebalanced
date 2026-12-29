# Sources

The edition, kit and standard model identifiers in src/editions.inc are adapted from Garage Lens, port/editions.h. See LICENSE-Garage-Lens.txt. The Kit Car uses the local VISE catalog mapping. Prices are read from the running game.

The PengVIn C header includes the contributors’ MIT notice. The timing helper comes from the shared local mod workshop.

Adapted scooter_focus.h and the story heap offsets from the local Kerosene 0.14.2 ScooterBros preview (upstream/src/vpreview.cpp, build 1794606036). The probe adds page reporting and caps candidate checks.

MIT License

Copyright (c) 2026 ACDevkit and the Kerosene contributors (https://github.com/ACDevkit/Kerosene, https://kerosene.gg)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

The public VISE ABI 1.10 header in src/vise.h is covered by LICENSE-VISE.txt. The local VISE bridge registration, upstream/core/src/offline_core.cpp, cash.cpp and include/vise/cash.hpp establish script tick dispatch and the bank balance and debit interfaces. The local Kerosene vehicles.cpp documents normalized health checks. Native identifiers were compared with PengVIn native_catalog.rs, VISE and ViceHook for timestamp 1794606036.

The 329 model IDs and names in src/catalog.inc come from the local VISE vehicle_catalog.hpp (upstream/plugins/vise-menu/src). See LICENSE-VISE.txt. The base item keys are derived from the model identifiers. The read-only selection observer uses the phone message format documented in VISE upstream/core/src/game_ui.cpp.

The price reader uses PengVIn’s guarded memory API and the running title's item shop. The public vehicle catalog at https://github.com/shyncf-source/gta6-runtime-hashes/blob/main/data/items/vehicles.tsv served as an independent check of base specification keys and purchase prices. No external price table is required at runtime.

Inventory layout references include the local Palmshift scripts/palmshift_rt.luau, Leering/PandaMart shop.rs and Save Garage engine/garage.py, engine/garagedata.py by NotHGM and contributors. All inventory access in this build is read only. The optional class metadata check uses type and field layouts described in ragetools/OpenRage crates/io/or-gta6-script/src/program/read.rs. It does not read script bodies.

The Scooter Bros and garage fee keys were cross-checked with https://github.com/shyncf-source/gta6-runtime-hashes/blob/main/data/items/fees.tsv. The phone app entry and highlight events were compared with the local Garage Lens scripts/GarageLens.luau. The VISE bridge provides balance checks, garage debits, conditional repair refunds, scrap credits and temporary text overrides. The garage payment design draws on the VISE cash service and wardrobe shop example.

The vehicle picture reader in src/ttpf.cpp and src/ttpf.h is the Kerosene reader from the VISE menu port. src/portrait_ids.h is the vehicle subset of its preview_data.hpp. See the notices below and LICENSE-VISE.txt for the VISE port. The vehicle list callback sequence was researched using Garage Lens by GreyTheImp and contributors. No vehicle artwork is bundled.
# Native picture reader

`src/ttpf.cpp` and `src/ttpf.h` come from [Kerosene](https://github.com/ACDevkit/Kerosene/tree/v0.13.0-alpha/src).
The extended catalogs use ACDevkit/Kerosene 61d9170 data/objects.txt, data/peds.txt,
data/vehicles.txt, data/vehicle_parts.txt, data/weapons.txt and vehicle body part lists from src/vehpresets.cpp.
The native preview mappings use Kerosene's vehicle picture research and the game catalog.
The reader includes a port of [bcpack-rs](https://github.com/Ahmet-Dedeler/bcpack-rs) by Ahmet Dedeler
(used under MIT), rANS tables from Microsoft's silicon-rans and Austin Appleby's public-domain MurmurHash3.

```
MIT License

Copyright (c) 2026 ACDevkit and the Kerosene contributors (https://github.com/ACDevkit/Kerosene, https://kerosene.gg)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

```
MIT License

Copyright (c) 2026 Ahmet Dedeler

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

```
MIT License

  Copyright (c) Microsoft Corporation.

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE
```


For the on-foot handoff, the nearby vehicle query uses the PengVIn 1.10 array layout also used by the local NPC Traffic Reactions mod. The GET_PED_NEARBY_VEHICLES hash and argument layout were checked against the local VISE 1.0.2.1 native profile and installed title. PandaMart’s shoplotcopy.rs documents the order of the four vehicle registration words.

Plate checks reference the component layout documented in VISE’s vise-menu scarlett_runtime.cpp. This mod reads the text mirror and visual glyphs for comparison only. The accompanying VISE license and original attribution are preserved.

The plate hardware checks reference the slot names in ViceNet’s vehslots.go and the caution in vicenet.cpp about toggling a fitted item. Both model slots were checked against the Granger and shared vehicle libraries on 1.0.2.1. VISE’s list_menu_helpers.luau documents the list’s enabled flag and the need to guard activation separately. The Contractor and Lightbar demonstrate the game’s next-frame control API.

The three Premium field names were cross-checked against NotHGM’s Save Garage (engine/savekeys.py). The paired runtime record types, phone presentation and BuckMe settlement were verified independently in isolated local copies on title 1.0.2.1. No save editor or game data is distributed.

Chapter 1 uses VISE's published cash interface and wallet path, with its original license in LICENSE-VISE.txt. Coastal Auto Care coordinates were cross-checked against VISE's world POI catalog, ViceHook's interior labels and Leonida Patrol. Flying Cars provided a reference for the phone event layout. The contact sequence, personal Ganado handoff and separate free and paid text IDs were identified on the local game build. No game data or save is included.

NotHGM’s Save Garage documentation in engine/vehiclenames.py and engine/garage.py identifies the NameOptions1 and NameOptions2 save columns and the two vehicle nickname label ranges. The phone reads the game’s own labels through VISE::_GET_TEXT_LABEL. No Save Garage code or word list is included.
