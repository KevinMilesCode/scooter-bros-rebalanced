# Test record

## V2 on copied story saves

Tests used isolated saves on build 1.0.2.1, Linux x86-64 and VISE 1.1.0-pengvin.1. Some tests used replenished funds, a higher plate-check chance or other test controls. The release package excludes the test harness.

| Area | Observed during V2 development |
| --- | --- |
| Catalog | Registration references matched 154 civilian models. Four additional models had prices in the data but were refused for registration and were removed. Restrictions can vary by individual spawn. |
| Orders | A test harness verified a new registration, debit and cargo record for 148 of the retained models. Six cost more than the $500,000 balance this test save allowed, even with Premium. Automated tests checked the prices of all six. No completed purchase was verified for those six. |
| Ownership | A $39,500 Dominator remained clean through saving, reloading, moving garages and delivery. The existing car of the same model kept its street registration. |
| Buyback | Returning the parked Dominator paid $27,650 once. A new Enduro could use the same bay. |
| Unlock | The early phone opened the showroom without enabling checkout. On a later save, two $39,500 listings cost $39,500 and $33,575 when the first unlocked Premium. Lucia saw Jason’s discount after a reload and bought a $255,000 Paragon for $216,750. |
| Patrols | With risk raised to 100% for the test, an obstructed plate prevented a check. A clear street plate led to a wanted star. The clean title was exempt. |

## Release candidate checks

On **0.24.3**, a Cloud white Paragon at 7th Avenue cost $255,000, taking BuckMe from $500,000 to $245,000. The car occupied bay 1 and unlocked Premium on a save with $980,000 of prior Carma purchases. A buyback paid $178,500, released the bay and brought the balance to $423,500. The shared notice appeared once after leaving the phone. A separate build of the public source matched the packaged library byte for byte.

On **0.24.2**, two Dominators in different garages retained separate references after loading. Returning the second paid $23,503 and left the first in Persistence Road. A Cloud white Paragon took the vacant 7th Avenue bay at the member total of $216,750. Scooter Bros showed a clean title and quoted and charged $163 once. The matching registration moved to the active vehicle list. The $1,950,000 Thrax blocked checkout with insufficient funds.

## Automated checks

Run `./scooter-bros/src/build.sh test` from the repository root to compile the library and run the simulated PengVIn host. The tests use simulated inventory, input, money and save events. No game files or user saves are required.

- **Carma** covers category and price order, photo and page transitions, input during checkout, purchase receipts, save isolation, milestone notices and buyback verification.
- **Phone** covers a 36-car list, the group separator, duplicates, input in both directions, blocked delivery, switching services and matching the submitted amount to the displayed selection.
- **Condition markers** cover all six conditions, a missing vehicle, conflicting readings and a changed registration. The simulated phone checks the rendered marker as the selection moves between two identical models in a 36-car list.
- **Rename** covers two word fields, redraws, malformed or missing labels, returning to the Rename action and rejecting the wrong registration. All 119 candidate label hashes were found in the local English text bank. The mapping to the live vehicle record still needs verification.
- **Joey** keeps the same shop and $26,000 vehicle value while the simulated chapter changes. Moderate damage goes from $325 in cash to $650 with BuckMe available. Minor damage after Chapter 1 costs $195.
- **Payments** cover a changed vehicle or amount, insufficient funds, canceling, a split payment, a failed repair and a single Premium refund. The disabled sales option leaves sale handling with the game.
- **Packaging** covers compilation, export and dependency checks, discovery, settings persistence and a rebuild from the extracted workshop ZIP. A separate test passed the Linux tarball through the PengVIn installer in a temporary folder. It rejected a corrupted copy, resolved VISE first, left the mod disabled on installation and passed enable, disable and upgrade checks. Download from a live release is a separate check.

The [list](images/vehicles.png), [total loss](images/condition.png), [delivery](images/delivery-only.png), [repair](images/delivery-repair.png) and [refund](images/premium.png) previews use the mod’s own 512 × 1024 phone renderer with sample records. The vehicle photo comes from the installed game. These previews show the layout at full resolution. They do not establish how the phone behaves in a running session.

## In-game observations on separate story saves

| Version | What happened |
| --- | --- |
| 0.23.4 | An eight-car list, condition markers and saved names appeared on the phone. Both service choices preserved the physical rear plate on the tested cars. Back kept Premium. Confirming the return paid $12,500 once, and the change survived reload. |
| 0.23.3 | Stockyard Speedshop and Rideout Customs charged the quoted $8,300 once each for a damaged Dubsta. Re-entering after repair restored upgrades. The screens tested offered neither registration nor sales. |
| 0.22.1 | [Xero Gas](images/fuel-only.png) showed **Garage required** with no repair price. Confirming the disabled row charged nothing. Refueling cost $28 and filled the tank from 23 to 50. |
| 0.22.0 | Stockyard offered the Bourbon Windsor for [the original $9,500](images/windsor-original.png) or [the standard $31,650](images/windsor-standard.png). Canceling preserved the balance. Buying charged $31,650 once and the registration persisted after reload. The 67 supported fees are catalog matches. Only the example was purchased in this check. |
| 0.21.11 | Joey charged $325 in pocket cash for moderate Ganado damage. The unmodified game charged $100 for comparable damage in a separate run. |
| 0.21.10 | [Joey’s minor repair](images/joey.png) took $98 from pocket cash. On a separate save a Granger delivery with repair charged $868 once, including $2 for distance. The rear plate remained visible. |
| 0.21.9 | At [Pay ’n’ Spray](images/garage-payment.png), canceling left the balance alone. Confirming later took $975 once from BuckMe. The inputs came from a virtual controller. Returning Premium with no daily credits left paid $12,500 once. The membership stayed cleared after reload. |

## What to check in game

Use a separate manual save. Take note of the vehicle, plate, engine condition, BuckMe and pocket cash before each comparison.

1. **Phone.** Scroll past five cars and through both groups using a physical controller. Check the photo, owner, bag and focus. Compare a clean car, a damaged car and one with unknown condition. Check the written condition against the marker and verify it stays with the same car as you scroll. Choose a nickname in both word slots. Confirm, cancel another change, reload, then reset. Compare two registrations of the same model.
2. **Pricing.** For a moderately damaged Granger with $1 distance, verify $101 and $867 on one screen. Switch services twice. Back out without a charge. Order once and compare the balance, damage and visible plate after arrival.
3. **Premium.** On a member save, Back must leave membership and funds alone. On a disposable copy only, confirm the return, verify one $12,500 deposit, save and reload. Nonmembers should see their vehicle list.
4. **Story and impound.** Check the first free tutorial repair at Joey’s before a paid visit. Confirm an actual impound blocks delivery until in-person pickup. Switch off **Scooter Bros replacement** for any mission requiring the original app.
5. **Other shops.** Compare any other customization layouts to the two tested shops. Check upgrades after leaving and re-entering. Dialogue sales keep the game’s own rules.
6. **Recovery.** If an amount changes unexpectedly, a plate disappears or a payment is unconfirmed, stop and return to the earlier save. Do not submit the same payment again.

[Player guide](../scooter-bros/README.md) · [Back to the overview](../README.md)

Game imagery in the previews and captures comes from the game by Rockstar Games. The images document gameplay and the mod’s interface. The installable package reads vehicle portraits from the player’s game and contains no screenshots.
