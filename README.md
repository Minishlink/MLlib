# MLlib
The *MLlib* (for Minishlink's Library) is a simple library to develop on Nintendo Wii.
Technically, it's a wrapper of libogc and others librairies. Coding with this lib on Wii is way easier now ! :-)

More info [on Wiibrew](http://wiibrew.org/MLlib).

## Template
To start a program, download the template and run `make` in it. The only thing to install is [Docker](https://www.docker.com/products/docker-desktop/):
```sh
curl -LO https://github.com/Minishlink/MLlib/releases/download/v1.4/MLlib-template-1.4.zip
unzip MLlib-template-1.4.zip && mv MLlib-template-1.4 my-game && cd my-game && make
```

If you have devkitPro, you can instead extract `MLlib-1.4.zip`, from the [releases](https://github.com/Minishlink/MLlib/releases), into `$DEVKITPRO`.

Here's the simple code to have the program running on Wii :
```C
#include <MLlib.h>

int main(int argc, char **argv) 
{
	ML_Init();
	ML_SplashScreen(); // You can delete this instruction, but please let it if you can :)
		
	while(1)
	{
		if(Wiimote[0].Newpress.Home) ML_Exit();
		
		ML_Refresh();
	}
	
	return 0;
}
```

## Build
With [Docker](https://www.docker.com/products/docker-desktop/), nothing else to install : `make docker-lib` builds the library, and `make docker-template` builds the template with it.

To test it, `make -C tests unit` runs on your computer, and `make -C tests dolphin` runs in [Dolphin](https://dolphin-emu.org/download/). What needs eyes and ears, mostly on a real Wii, is in the [manual tests](tests/manual/README.md).

See the [documentation](https://minishlink.github.io/MLlib/), which `make docker-docs` makes in `doxygen/html`, and [what changed](CHANGELOG.md).

To make a release, set the version in `template/Dockerfile` and in this file, date its section of the changelog, push, then run the `release` workflow in the Actions tab of GitHub. It also publishes the documentation. `make release VERSION=<version>` makes the same files on your computer, in `release`.

## Authors :
 * Minishlink

## Special Thanks :
 * Chaosteil
 * Cid2Mizard
 * Crayon
 * Dhewg
 * Dykam
 * EvilSpoon
 * Feesh
 * Mollusk
 * Morukutsu
 * NoNameNo
 * Svpe
 * T4ils
 * WntrMute
 * Zeblackos
and these communities :
 * www.dev-fr.org + IRC Channel #dev-fr
 * www.nintendomax.com
 * www.wiibrew.org + IRC Channel #wiidev
 * www.wiigen.fr
 
This project was moved from https://code.google.com/p/mllib/
