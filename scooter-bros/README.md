# Vehicle Ownership Rebalanced 0.23.3

*Make vehicle ownership matter.*

Bring your car back damaged, pay Scooter Bros to fix it, or drive it to a garage and save the service fee. Garage prices depend on the car and its condition. Gas pumps sell fuel only.

## Before you play

Use GTA VI story mode 1.0.2.1 on Linux x86-64 with PengVIn ABI 1.10, the native PengVIn build of VISE and `libcairo.so.2`. The tested VISE version is `1.1.0-pengvin.1`. The mod uses English text. It requests no network permission. VISE has its own settings.

**Make a separate manual save.** Your game can save payments, registrations, sales and Premium cancellation. Disabling the mod cannot reverse those changes.

Close the game and launcher. For a manual installation, extract the entire `scooter-bros` folder into PengVIn’s mods directory. Check for `mods/scooter-bros/mod.toml` and `mods/scooter-bros/libscooter_bros.so`. Back up any previous version outside that directory. Keep the folder name to retain existing settings.

Enable VISE and **Vehicle Ownership Rebalanced** in PengVIn. Start the game and open **Pause → PengVIn → Mods → Vehicle Ownership Rebalanced** to choose the features you want. Change the settings outside the phone or shop, then reopen it.

## Getting your car back

Open **Scooter Bros** on the in-game phone. The list follows the game's order. **J** and **L** identify Jason and Lucia. The bag indicates stored items. A shared or unverified vehicle may have no letter. The model appears under the photo even when the car has a nickname. For duplicate models, compare the vehicle IDs and highlight each row so the app can match it to its registration.

**Condition markers** appear beside each car. Green means no repairs are needed. Yellow, orange and red dots mean minor, moderate and severe damage. A red warning triangle means disabled and a red X means totaled. Highlight an available car to read its condition below the photo.

A gray dash means the app cannot verify the condition. This can happen after loading a save, when two cars share a model, or when a damaged car has no recent reading. The app never estimates severity from the original repair price.

Choose a car and check the quote. **Request** starts highlighted. On an eligible damaged car, press **Left** or **Right** before confirming.

| Choice | What you pay | What happens |
| --- | --- | --- |
| Delivery only | $100 plus distance | The car comes back with its existing damage. |
| Delivery + repair | Delivery, garage repair and 20% of the repair bill | The car arrives repaired. |

A moderately damaged Granger with $1 in distance charges costs **$101** for delivery alone or **$867** with repairs. The garage repair is $638 and Scooter Bros adds $128. The check mark shows your selection. Confirm **Request** once to order. BuckMe covers the entire phone charge.

**Why is there only one option?** A clean car just needs delivery. To offer delivery without repairs for a damaged car, the mod needs to find the actual vehicle, verify its registration and capture its damage. If it cannot, the cheaper choice may be missing. The engine and body can retain their damage while individual dents or panels look different. A changed registration or condition can cancel an order.

The game's delivery boundaries still apply. An unregistered car does not appear just because you drove it. Impounded vehicles require pickup in person. **Set / remove destination** toggles the waypoint. In **Rename**, the two **Choose Name** rows form one nickname. Canceling returns to Rename. If a name cannot be verified, the model is shown instead.

### Already have Premium?

Scooter Bros now bills trips in dollars. The replacement cannot spend Premium credits. Loading the game never cancels a membership.

- **Return Premium** ends the membership, removes remaining credits and requests a one-time **$12,500 BuckMe refund**. Wait for confirmation, then reopen Scooter Bros. Saving makes the change permanent.
- **Back** closes the app and keeps Premium. The offer returns next time. To continue using Premium, turn off **Scooter Bros replacement** and reopen the phone.
- Without Premium, you go straight to your vehicles. You cannot buy Premium through the replacement.

If a refund is unconfirmed, check your balance before saving. Avoid repeating the request. Reload the earlier save if the result is wrong.

## Garage repairs

Stop in the driver’s seat and select **Repair**. Review the vehicle, damage, total and payment sources. Press **A / Cross** or **Enter** to review. Release it, then confirm once to pay. Use **B / Circle**, **Esc** or **Backspace** to cancel. Stay stopped until the receipt appears. If the stock checkout appears unexpectedly or the charge looks wrong, back out and reload the earlier save before trying again.

After Chapter 1, garages take BuckMe first and pocket cash for any shortfall. A $638 repair with $500 available in BuckMe needs $138 in cash. The home stash is untouched. At gas stations, **Garage required** blocks repairs. Refueling still works.

### What sets the price?

The repair basis is **25% of the model’s stock value**. The damage rate applies to that basis. The mod rounds once to the nearest dollar and caps the first four tiers. Vehicle upgrades, registration discounts and how much you actually paid do not change the bill. A comparable estimate fills in missing stock values. Damage progression stays the same.

| Damage | Rate on the basis | Garage maximum | $25,500 Granger | $130,000 Cavalcade XL |
| --- | ---: | ---: | ---: | ---: |
| Minor | 3% | $5,000 | $191 | $975 |
| Moderate | 10% | $40,000 | $638 | $3,250 |
| Severe | 40% | $150,000 | $2,550 | $13,000 |
| Disabled | 60% | $300,000 | $3,825 | $19,500 |
| Totaled | 75% | Uncapped | $4,781 | $24,375 |

### Chapter 1

Joey’s first free repair stays under story control. During the rest of Chapter 1 at Coastal Auto Care, Joey charges **half the standard garage quote in pocket cash**. For the Ganado that’s $98 for minor damage, $325 for moderate damage or $1,300 for severe damage.

**The discount ends after Chapter 1**, even at the same shop. A minor Ganado repair then costs $195 and a moderate one costs $650. BuckMe pays first, with pocket cash covering any shortfall.

Call Joey from Contacts for delivery. There is no paid repair choice on that call. A verified drivable personal truck keeps its damage. A verified totaled truck can return with roughly 30% engine health to reach a garage. Give it a moment to park. If the truck has unloaded, the handoff cannot be verified or someone else is driving it, the game handles delivery normally.

## Registration and sales

**Standard registration fees** uses the ordinary model's fee on 67 supported discounted editions. Check the normal **Register** row and the game's warning about losing a special name. You still need enough funds and a free slot. Free gifts, existing registrations, unsupported finds and regular models keep their usual rules.

| Find | Original fee | Standard fee |
| --- | ---: | ---: |
| Bourbon Windsor | $9,500 | $31,650 |
| Charred Toros | $8,950 | $29,900 |
| Bloodbath Phoenix | $3,550 | $11,900 |
| Gentrifier Comet | $9,350 | $31,250 |
| Revival Kit Car | $100 | $10,000 |

**Damage-based sales is off by default.** The game controls the menu, confirmation and payout, including wrecks. Turn it on only if you want condition deductions on supported shop menus. A verified damaged car in storage pays the clean offer less the standard garage bill, with a $250 minimum. A verified total loss pays $250. Clean offers stay unchanged. Dialogue sales, story locks and protected cars keep the game's rules.

Empty the trunk and check the name, price and slot before confirming a sale. If condition is unknown after loading, inspect the car first. Confirm once and verify the slot and BuckMe balance. Do not retry an unconfirmed payment. A saved sale removes the vehicle and fitted parts permanently.

## Settings and recovery

| Setting | Default | What it controls |
| --- | --- | --- |
| Enabled | On | Controls the mod after you enable it in the launcher. The package starts disabled in PengVIn. |
| Scooter Bros replacement | On | Phone orders, Premium returns and Joey’s delivery changes. Turn it off if a mission needs the original app. |
| Shop repairs | On | Garage checkout, Joey’s paid repair price and fuel-only gas stations. |
| Standard registration fees | On | Normal model fees for supported discounted finds. |
| Damage-based sales | Off | Condition deductions in supported shop menus. |
| Damage estimates | Off | An estimate when the damage tier changes. The automatic estimate does not place an order. |
| Estimate current repair | Button | Compare the garage bill with the repair charge through Scooter Bros before delivery. Press once while driving. |
| Check interval (ms) | 50 | Sets how often the phone is checked. Raising it can delay the display. |
| Service log | On | Records local information about service selections, prices and balance changes. |
| Performance log | On | Writes local timing summaries every ten seconds and at normal shutdown. |

Avoid running multiple mods that replace the same phone screen, vehicle service or shop checkout. There are no extra hotkeys. If a problem occurs, cancel any open transaction. Disable the mod in PengVIn and restart. To uninstall, close both programs and move the scooter-bros folder outside the active mods directory. To restore a previous build, replace it with your backup. Restore your earlier story save to undo a saved purchase, sale or Premium return.

The updated phone layout, condition markers and saved nicknames have passed simulated tests. In-game checks are still needed for these features, general customization shop menus, a physical controller, the first free Joey visit and pickup from an actual impound. Individual crash deformation can change on delivery.

For support, open an issue in the official GitHub repository. Include the mod, game, PengVIn and VISE versions, your chapter, the vehicle, the service and the displayed and charged prices. Share only relevant log lines. Omit saves, account details and personal paths.

See `LICENSE` for personal use and redistribution terms. See `CREDITS.md`, `LICENSE-VISE.txt` and `LICENSE-Garage-Lens.txt` for the third-party sources and notices.
