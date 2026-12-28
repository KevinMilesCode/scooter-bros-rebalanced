# Vehicle Ownership & Repair Rebalance 0.21.11

Repairs cost more as damage increases. Scooter Bros can bring you a damaged car for the normal delivery fee. Choose repair if you want to pay for it. In Chapter 1, Joey delivers your truck and discounts repairs at his shop. The game handles vehicle sales by default.

Private playtest for GTA VI story mode 1.0.2.1, PengVIn ABI 1.10, native PengVIn VISE (plugin ABI 1.10) and Linux libcairo.so.2. English text. **Use a separate story save.**

## Joey and Chapter 1

Let the game handle the first free repair and its tutorial. If the game offers a free repair you should see its own prompt and pay nothing. The mod keeps no visit counter. It waits for the separate paid repair prompt at Coastal Auto Care.

For a subsequent paid visit, stop in the driver’s seat and check the quote at the bottom of the screen. Joey charges **half the standard garage quote in pocket cash**. On the $26,000 Ganado that means $98 for minor damage, $325 for moderate damage or $1,300 for severe damage. Review the total, release the button and confirm once. Use **B / Circle or Esc** to leave the receipt. If a stock paid prompt appears on its own, back out without buying.

Call Joey from Contacts for the usual delivery. There is no paid repair choice on that call. A damaged, driveable Ganado should come back with its damage. A totaled Ganado should return with about 30% engine health so you can reach a garage. Give it a moment before getting in. The mod only intervenes on a verified personal truck and matching handoff. It leaves the original service alone if the source has unloaded, the registration or condition cannot be checked, or another driver is in the seat. Turn off **Scooter Bros replacement** to restore original deliveries. **Shop repairs** controls the checkout.

For the distance test, leave the damaged truck parked, walk about 120 metres away and call Joey. Stay on foot until it parks. Check the rear plate and engine condition before driving. The game can move the original truck without switching the camera. This build recognizes that handoff as well as the nearby one.

## Scooter Bros navigation

The list follows the game’s order. **J** means Jason and **L** means Lucia. The bag shows stored items and can appear alongside either letter. Shared or unverified rows can have no letter. **My Vehicles** and **Garage** can both offer delivery. Impounded vehicles require in-person pickup.

Open a vehicle to see the quote. **Request** starts highlighted. Check the service and total before pressing confirm again. If delivery is blocked, **Request unavailable** cannot place an order. Use Back to leave.

On a standard dollar screen, move down for **Back to vehicles**, **Set / remove destination** or **Rename**. Destination toggles the game’s waypoint. Rename opens the game’s name picker. Canceling it returns to Rename, so confirming again won’t place an order. Opening another vehicle starts at Request again. The custom list uses model names and may omit a saved nickname.

## Garage payments after Chapter 1

The garage uses BuckMe first, then shows the pocket cash needed for any shortfall. A $638 repair with $500 in BuckMe uses $138 cash. Check the amounts on review. If the split changes, review again. A failed repair with verified payment returns money to the original sources. If payment can't be verified, check both balances before proceeding. The home stash is never charged. Scooter Bros orders still use BuckMe.

| Condition | Rate on the repair basis | Maximum garage price |
|---|---:|---:|
| Minor | 3% | $5,000 |
| Moderate | 10% | $40,000 |
| Severe | 40% | $150,000 |
| Disabled | 60% | $300,000 |
| Totaled | 75% | No cap |

The repair basis is **25% of the stock model value**. This approximates normal registration. The game showed $7,250 for a $29,000 Shifter and charged $20,750 for an $83,000 Dubsta. A free find, discounted registration or installed upgrades have no effect. A missing stock price uses a comparable estimate where available. Registration prices stay unchanged. Round the repair once to the nearest dollar, then apply the tier cap. Scooter Bros adds 20% of the garage price and the usual delivery charge.

A $130,000 Cavalcade XL uses a $32,500 basis. A garage charges $975 minor, $3,250 moderate, $13,000 severe, $19,500 disabled or $24,375 totaled. The Scooter Bros rebuild is $29,250 plus delivery.

### Garage checks on disposable copies

On the previous price schedule, the full-width prompt at Coastal Auto Care showed $3,900 on a $130,000 Cavalcade XL with minor damage. With $200 in BuckMe and $15,000 in cash, the receipt showed $200 from BuckMe and $3,700 in cash. After exit the balances were $0 and $11,300. In Chapter 1 the same shop charged the Ganado $390 from cash. Enter opens Review, a second press pays, and Esc closes the receipt. Canceling at Review cost nothing.

## Existing Scooter Bros Premium

Open Scooter Bros in free roam. If you already have Premium, the first screen offers a **$12,500 refund to BuckMe**.

1. Choose **Return Premium** to give up your membership and all unused credits. Back keeps Premium and pays nothing. This step does not request a car.
2. Wait for the deposit. Reopen Scooter Bros to see your vehicles. Pick one and review the dollar total before confirming an order.
3. Save normally to keep the change. Returning Premium is permanent on that save. Removing the mod or switching off the replacement will not restore the membership. Keep a separate save from before the return if you may want to undo it.

Players without Premium go straight to their vehicle list. The replacement blocks new Premium purchases. A custom membership is deferred to V2. If the mod cannot verify your membership, it will not issue a refund. If you see an unconfirmed credit warning, check BuckMe before saving and avoid repeating the request. If the membership or balance is wrong, reload the earlier save.

### Verified on a copied story save

Returning Premium increased BuckMe from $137,483 to $149,983. A fresh launch from a copy of the resulting autosave kept that balance, found no membership and showed the normal eight-car list. An available Caracara 4x4 showed a $100 base rate and $13 for distance. One confirmation deducted $113. A separate Back test kept Premium and the original balance.

Loading the earlier member after the refunded save in the same session restored the correct offer and balance. Back and reopening kept the membership. In another isolated 0.21.9 test, the original app showed 0/3 credits after three deliveries. Returning Premium still paid $12,500 once. The eight-car list and $149,983 persisted on reload. The original and replacement apps both quoted $178 for the same clean Buggy delivery.

### Delivery only on a separate story copy

On the previous price schedule, the damaged Cavalcade XL showed **$101 Delivery only** and **$62,501 Delivery + repair**. Returning to Delivery only and confirming deducted $101 once. Before and after screenshots showed the same rear plate. The engine stayed at 50%. In a run with additional hood damage the game returned the hood with a higher damage reading even though overall body health matched to four decimals. The mod does not guarantee an exact copy of every dent.

## Check the Granger on a spare save

Use a separate save with a visibly intact plate. The service log compares the plate hardware, text and glyph data without recording the characters. A matching reading cannot prove the plate is visible.

### Scooter Bros

1. Start with a registered car that still drives. Check the plate before and after damaging the car, then park and walk far enough away to qualify for delivery.
2. Open **Scooter Bros**. On the three-car save, one Down press should move from the Granger to the Dominator Buggy. One Up should move back. Try a tap each way with the D-pad and check that the controller prompts stay on screen. The ’72 Tulip should remain on the list. Unavailable vehicles stay visible.
3. Open the vehicle details. Use Left or Right on the D-pad or keyboard to select **Delivery only** or **Delivery + repair**. At $1 distance, a minor Granger should cost **$101** or **$330** respectively. Back cancels.
4. Order **Delivery only** once. Check the original damage and the plate when the driver gets out, before entering. You can turn around immediately. The scooter rider can still be nearby. Wait five seconds for the fittings check. If the plate remains missing, stop and keep the earlier save intact.

For a moderately damaged Granger and $1 distance, expect **$101** for delivery alone or **$867** with repair. The latter includes a $638 repair, $128 service fee and $101 delivery. The game decides availability for registered cars and takes the fare. Delivery only on a damaged registered car requires a live vehicle, a verified inventory location and a matching copy of its stored damage. A changed registration or unverifiable damage copy cancels the request. An impounded car requires in-person pickup.

The vehicle list follows the game’s order. It shows up to five cars and scrolls as you move. Numbers on the left show your place in the list. When the list contains two of the same model, look below the photo for the selected vehicle’s ID. It matches the ID in **Stored Vehicles** and appears again on review. The review checks the registration before showing a damage quote for a duplicate.

### Pay ’n’ Spray

1. Stop in the driver’s seat of a damaged car and open the normal shop menu. Look for **Repair for** with your vehicle name, damage and payment breakdown. A full-width prompt replaces the game’s paid question. At Pay ’n’ Spray the quote covers the original lower-left price. The game’s Repair row may still look active. Check that Review opens a full-width payment question before any deduction.
2. Press **A / Cross** or **Enter** to review the price. The confirmation should show the same amount. For a $25,500 Granger, minor damage costs **$191**, moderate **$638** and severe **$2,550**.
3. To pay, release the button and press again on **Confirm payment**. Use **B / Circle**, Esc or Backspace to cancel. At Pay ’n’ Spray, Back from payment returns to the lower-left quote. The quote stays while the same driver and damaged vehicle are stopped in the bay. Another Back closes it. The original label may return after closing the quote. Selecting Repair should open a new quote without charging. Use Back to leave a full-width receipt.
4. Stay stopped until the receipt appears. Check the plate, the repair and both balances on departure. If payment is unconfirmed, the amount is wrong or the stock checkout opens, stop and reload the spare save. Do not retry.

The V1 picker only shows vehicles from the game’s Scooter Bros list. Driving an unregistered vehicle does not add a delivery option.

## Gas stations

Select Services at a pump. **Garage Required** should be grey. **Refuel** stays available. At Rockridge Xero Gas, the game charged $28 in pocket cash to fill the tank from 23/50 to 50/50. The engine stayed at 85% and BuckMe was unchanged.

## Controls and limitations

Open Pause → Settings → PengVIn → Mods → Vehicle Ownership & Repair Rebalance.

- **Shop repairs** starts on and controls the garage and gas station changes.
- **Scooter Bros replacement** starts on and uses the original phone icon. Switch it off and reopen the app to use the original app during a mission. There is no automatic mission bypass.
- **Damage-based sales** starts off, including on upgrade. It only applies to supported shop menus. Dialogue sales use the game’s prices. Choose the setting before opening a shop. Finish or cancel any open sale review before switching.

Prices ignore modifications. There are 69 estimated base values. Damage progression and clean sale prices are unchanged. The full mod is still in development.

## Vehicle sales

With **Damage-based sales** off, the normal menu, confirmation, removal and payout stay with the game, even for totaled cars. The mod does not install its sale hooks. Leave this off for the same sale rules you had without the mod. The game may pay a different amount than its displayed quote.

### Optional damage-based sales

Use Pay ’n’ Spray or another supported shop. **Stored Vehicles** is the shop tab. The only phone app this mod changes is Scooter Bros. There is no separate surrender app or free disposal action. Retrieve impounded cars in person. Bonus vehicles, story locks and other protected vehicles keep their original restrictions.

Look for the vehicle, price and Sell control in the lower left. A clean car keeps the game’s offer. For a verified damaged car in storage, subtract the standard repair bill from the clean offer, with a $250 minimum. A verified total loss pays $250. The shop does not repair the car first. The repair deduction excludes the phone fee. Inspect a car in person if the damage tier is unavailable after loading a save. The amount the game would charge by itself cannot prove a total loss. Dialogue sales through mission contacts are outside this option.

Review the name and amount on the game's confirmation. Back cancels. Confirm only once. A sale permanently removes the car and fitted parts. Empty the trunk first. Read the game's cargo warning on ordinary sales. For a repriced sale the mod checks the registration, cargo and neighboring cars again before removal. Only after verifying that the slot is vacant twice does it request one payment to BuckMe. Stop and check storage and BuckMe if the amounts differ or the payment is unconfirmed. There is no automatic retry. Wait for an in-game save before quitting.

## Install or revert

Close GTA and PengVIn. Keep a copy of the previous scooter-bros folder outside the active mods list. Extract the ZIP into PengVIn's mods directory so mods/scooter-bros/mod.toml exists. Enable VISE and this mod. Preserve the existing PengVIn configuration. To revert, close both programs, move this version out and put the saved folder back. Restarting with the mod disabled removes its hooks and temporary text.
