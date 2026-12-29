# Vehicle Ownership Rebalanced

- **Scooter Bros** lets you compare two prices before ordering an eligible car. Choose delivery as-is or pay for repairs on the way.
- **My vehicles** shows photos, nicknames, condition, owner initials and cargo. Impounded cars require pickup in person.
- **Garage repairs** cost more for valuable cars and serious damage. Drive to the shop to save the 20% repair service fee. Gas stations sell fuel only.
- **Joey** charges half price in cash after the free story repair in Chapter 1. His deliveries preserve damage on verified trucks and can bring a wreck back just running.
- **Premium** members can return their membership for $12,500 in BuckMe or back out and keep it.
- **Registration** costs the standard model fee for 67 discounted special editions. Free gifts stay free.
- **Optional damage-based sales** deduct repair costs on supported shop menus and pay $250 for verified wrecks. This setting starts off. Dialogue sales stay unchanged.

[Releases](https://github.com/KevinMilesCode/scooter-bros-rebalanced/releases) · [Install](#install) · [Repair prices](scooter-bros/README.md#what-sets-the-price) · [Already have Premium?](#already-have-premium) · [Settings](scooter-bros/README.md#settings-and-recovery) · [Build and test](#build-from-source)

**GTA VI story mode** · Linux x86-64 · Title 1.0.2.1 · PengVIn ABI 1.10 · VISE

## One car, two ways home

| Choose your vehicle | Delivery only · $101 | Delivery + repair · $867 |
| :---: | :---: | :---: |
| [![Vehicle list showing moderate damage, Jason’s initial and a cargo badge on the Granger nicknamed Dream Car](docs/images/vehicles.png)](docs/images/vehicles.png) | [![Delivery only selected for $101 with existing damage retained](docs/images/delivery-only.png)](docs/images/delivery-only.png) | [![Delivery and repair selected for $867 including a $638 garage bill and $128 service fee](docs/images/delivery-repair.png)](docs/images/delivery-repair.png) |

*Phone previews rendered by the mod with a sample Granger. Select an image to see the full screen.*

**Check the condition beside each car.** Green means no repairs are needed. Yellow, orange and red dots mean minor, moderate and severe damage. A [warning triangle means disabled, a red X means totaled and a gray dash means unknown](docs/images/condition.png). Highlight an available car to read its condition under the photo.

Choose your car and leave **Request** highlighted. Press **Left** to keep the damage or **Right** to include repairs. Both totals include delivery. Confirm once to pay through BuckMe.

In this example the trip costs $100 plus $1 for distance. The garage would charge $638 for moderate damage. Having Scooter Bros repair it adds a 20% service fee of $128. **Drive it to the shop yourself to save the fee.**

The game still decides where you can order a delivery. If the mod can’t verify a damaged car and preserve its condition, delivery alone may be unavailable. Pick up impounded vehicles in person.

## At the garage

| Pay ’n’ Spray | Joey’s shop in Chapter 1 |
| :---: | :---: |
| [![A minor Cavalcade XL repair at Stockyard costs $975 in BuckMe](docs/images/garage-payment.png)](docs/images/garage-payment.png) | [![Joey confirms a $98 pocket cash payment for the Ganado after his 50% discount](docs/images/joey.png)](docs/images/joey.png) |
| Review the bill before paying. Garages use BuckMe first, then cash. | After the free story repair, Joey takes pocket cash and charges half price. **The discount ends after Chapter 1.** |

A dent and a wreck carry very different bills. A minor repair on a Granger costs **$191**. A rebuild costs **$4,781**. Upgrades don’t increase the price. [See all five tiers and caps.](scooter-bros/README.md#what-sets-the-price)

- **Joey’s deliveries** preserve damage on a verified personal truck. A totaled truck can come back just running so you can reach the garage.
- **Gas stations** still let you refuel. [Garage required at Xero Gas](docs/images/fuel-only.png) replaces the repair offer.
- **Selling** follows the original rules by default. The optional **Damage-based sales** setting deducts repairs on supported shop menus and pays $250 for verified wrecks. Dialogue sales and protected vehicles keep their original rules.

## Registering special finds

The same Bourbon Windsor at Stockyard shows how **Standard registration fees** works. The Register menu uses the ordinary model’s price for 67 supported discounted editions. Free gifts and vehicles you already own stay as they were.

| Original fee · $9,500 | Standard fee · $31,650 |
| :---: | :---: |
| [![Original Bourbon Windsor registration price of $9,500](docs/images/windsor-original.png)](docs/images/windsor-original.png) | [![The same Bourbon Windsor showing the standard $31,650 registration fee](docs/images/windsor-standard.png)](docs/images/windsor-standard.png) |

*Shop and pump images are in-game captures from earlier builds. [See the test record and remaining checks.](docs/PLAYTEST.md)*

## Already have Premium?

**Opening the game never cancels Premium.** The replacement bills in dollars, so members see a [one-time refund offer](docs/images/premium.png) when they open Scooter Bros. Returning Premium refunds **$12,500 to BuckMe** and removes unused credits. Saving makes this permanent.

Press **Back** to keep Premium and leave the app. To continue using credits, turn off **Scooter Bros replacement**. Players without Premium go straight to the vehicle list.

## Install

**Make a separate manual save first.** Disabling the mod cannot undo payments, sales, registrations or a saved Premium return. Install the native PengVIn version of **VISE** and the Linux Cairo runtime (`libcairo.so.2`). The tested VISE build is `1.1.0-pengvin.1`.

### From PengVIn

Once the release is available, open **Mods → Browse → Sources**, paste the link below in **Source link** and select **Add**.

```text
https://github.com/KevinMilesCode/scooter-bros-rebalanced
```

Find **Vehicle Ownership Rebalanced** in **Browse**, choose **Install** and enable it alongside **VISE** under **Installed**.

### Manual install

1. Get the **scooter-bros-0.23.3-linux-x86_64.tar.gz** package from [Releases](https://github.com/KevinMilesCode/scooter-bros-rebalanced/releases). GitHub’s automatic source archives require a build.
2. Close the game and PengVIn. Back up the old mod folder outside the mods directory. Extract the entire `scooter-bros` folder to `~/.local/share/PengVIn/mods/` or your custom mods directory.
3. Check that `mod.toml` and `libscooter_bros.so` sit directly in `mods/scooter-bros/`. Enable **VISE** and **Vehicle Ownership Rebalanced** in PengVIn.

**Upgrading from Scooter Bros Rebalanced?** Keep the `scooter-bros` folder name for your settings. Use the same install method for upgrades. If you switch from a manual installation to Browse, move the old folder outside the mods directory first.

In game, open **Pause → PengVIn → Mods → Vehicle Ownership Rebalanced**. You can switch phone delivery, shop repairs, registration fees and damage-based sales independently. **Damage estimates** shows changes while driving and **Estimate current repair** gives a one-time comparison. [See the defaults, diagnostic logs and removal instructions.](scooter-bros/README.md#settings-and-recovery)

**Known limits.** Individual dents can look different after delivery. The refreshed phone, condition markers and saved nicknames have passed simulated tests. In-game checks are still pending for those features, general customization shops, physical controller input, the first free repair and pickup from an actual impound. If a mission needs the original phone app, switch off **Scooter Bros replacement** and reopen it.

## Support

[Report an issue](https://github.com/KevinMilesCode/scooter-bros-rebalanced/issues) with your game, PengVIn, VISE and mod versions, the car, your chapter and what happened. For billing problems, include the quote and actual balance change. Leave out saves and personal information.

## Build from source

On Linux with Bash, a C++17-capable G++ and the Cairo runtime, run this from the repository root.

```sh
./scooter-bros/src/build.sh test
```

The command builds `scooter-bros/libscooter_bros.so` and runs the simulated host without starting the game. For a manual source install, put the library and `mod.toml` in `mods/scooter-bros/` and keep the accompanying notices.

Personal play is permitted. Redistribution, modified releases and sales require permission from KevinMilesCode. Third-party materials retain their own terms.

[Terms](LICENSE) · [Player guide](scooter-bros/README.md) · [Test record](docs/PLAYTEST.md) · [Credits](scooter-bros/CREDITS.md) · [VISE license](scooter-bros/LICENSE-VISE.txt) · [Garage Lens license](scooter-bros/LICENSE-Garage-Lens.txt)
