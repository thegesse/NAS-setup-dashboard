export const nasSetupGuide = {
	en: {
		title: 'Build an Ubuntu Server NAS',
		intro: 'Turn an unused desktop, laptop, or small computer into an Ubuntu Server, connect to it securely, and make selected storage available to your home devices.',
		navigation: 'Ubuntu Server NAS guide sections',
		sections: [
			{
				id: 'hardware',
				title: '1. Prepare the computer and storage',
				paragraphs: [
					'An old computer can work well. Check the CPU architecture against the services you plan to run. A 64-bit x86 computer is the broadest fit; Raspberry Pi and other ARM systems can run many services, but check each image supports that architecture.',
					'A practical starting point is 8 GB RAM, a small SSD for Ubuntu and application data, and a separate disk for files and media. Four GB can work for a small setup. Prefer Ethernet for a server; use Wi-Fi if cabling is not practical. Keep the computer ventilated and use a UPS if an abrupt power loss would be a problem.',
					'Plan how the disks will be used before installing. The Ubuntu installer can erase the disk you select. Do not choose a disk containing files you want to keep. A RAID array can help with availability, but it is not a backup.'
				],
				links: [['Ubuntu Server system requirements', 'https://ubuntu.com/download/server']]
			},
			{
				id: 'download-install',
				title: '2. Download Ubuntu Server and install it',
				paragraphs: [
					'On another computer, download the current Ubuntu Server LTS ISO from Ubuntu. Use a USB image writer such as Rufus on Windows or Disks/balenaEtcher on Linux to write the ISO to a USB drive. Writing the image erases that USB drive.',
					'Connect a monitor and keyboard to the server for the first install, insert the USB drive, and use the computer’s boot menu to start from it. Follow the installer language, keyboard, and network screens. Ethernet with DHCP is the easiest first setup.',
					'For storage, choose the SSD intended for Ubuntu. Read the disk summary carefully before confirming changes: the selected disk will be repartitioned and its existing data can be erased. Leave separate data disks unselected until Ubuntu is installed.',
					'Create a hostname such as nas, and create a normal user with a strong password. On the SSH setup screen, select Install OpenSSH server. You can import a public key there if you already have one; otherwise install the server now and add the key after first boot. Finish the install, remove the USB drive when prompted, and reboot.'
				],
				links: [['Download Ubuntu Server', 'https://ubuntu.com/download/server'], ['Official installation walkthrough', 'https://ubuntu.com/tutorials/install-ubuntu-server'], ['Ubuntu Server installation reference', 'https://ubuntu.com/server/docs/installation/']]
			},
			{
				id: 'first-boot',
				title: '3. Connect it to your router and update it',
				paragraphs: [
					'Connect the server to the home router with Ethernet when possible. For Wi-Fi, configure it during installation or use Ubuntu Server’s Netplan networking guide. In the router, create a DHCP reservation for the server so its local address stays stable. A reservation is usually simpler than manually setting a static address on the server.',
					'Log in at the server console after the reboot. Check its address, then apply updates:'
				],
				code: 'hostname -I\nsudo apt update\nsudo apt full-upgrade',
				paragraphsAfterCode: [
					'Write down the local address shown by hostname -I, for example 192.168.1.40. From another computer on the same home network, test that the server answers at that address before setting up remote access.'
				],
				links: [['Ubuntu Server networking and Netplan', 'https://ubuntu.com/server/docs/configuring-networks/']]
			},
			{
				id: 'ssh-keys',
				title: '4. Set up SSH keys from your computer',
				paragraphs: [
					'SSH gives you a terminal on the server without needing a monitor. Keep the private key on your computer. Only copy the matching public key to the server. If you did not select OpenSSH during installation, install it from the server console with the commands below.'
				],
				code: 'sudo apt install openssh-server\nsudo systemctl enable --now ssh',
				items: [
					'On Linux or macOS, create a key on the computer you will connect from with ssh-keygen -t ed25519 -C "nas". Accept the default file location and choose a passphrase. Then run ssh-copy-id <username>@<nas-lan-address>; it will ask for the Ubuntu user password once to install your public key.',
					'On Windows PowerShell, create the key with ssh-keygen -t ed25519 -C "nas". Then run Get-Content "$env:USERPROFILE\\.ssh\\id_ed25519.pub" | ssh <username>@<nas-lan-address> "umask 077; mkdir -p ~/.ssh; cat >> ~/.ssh/authorized_keys". This also asks for the Ubuntu user password once.',
					'Test from the client with ssh <username>@<nas-lan-address>. The first connection asks you to verify the server host key. Compare the fingerprint with the server console if you want to verify it. After the key works, do not copy id_ed25519 (the private key) to the NAS or share it.'
				],
				links: [['Ubuntu OpenSSH server guide', 'https://ubuntu.com/server/docs/service-openssh/']]
			},
			{
				id: 'remote-ssh',
				title: '5. Connect from outside your home',
				paragraphs: [
					'For remote SSH, put the NAS and your own computer on a private VPN such as Tailscale. Install Tailscale on Ubuntu and on the computer you carry, sign both into the same tailnet, and approve the NAS in the admin console if device approval is enabled. Tailscale assigns a private address and can provide a MagicDNS name.',
					'When away from home, connect with ssh <username>@<nas-magicdns-name> or ssh <username>@<nas-tailscale-ip>. Use the same SSH key setup as on your home network. For this dashboard’s Tailscale container option, follow the Tailscale service guide and verify that SSH to the Ubuntu host works over the tailnet.',
					'Do not forward port 22 from the router to the public internet as the default way to get remote access. If you enable Ubuntu’s firewall, allow the SSH path you intend to use before enabling the firewall, then test a second SSH connection before closing the current one. Tailscale’s ACLs control which tailnet devices may connect.'
				],
				links: [['Install Tailscale on Linux', 'https://tailscale.com/docs/install/linux'], ['Connect to devices over Tailscale', 'https://tailscale.com/docs/how-to/connect-to-devices'], ['Ubuntu firewall guide', 'https://ubuntu.com/os/docs/latest/how-to/security/firewalls/']]
			},
			{
				id: 'nas-storage',
				title: '6. Add storage and make it a file server',
				paragraphs: [
					'Ubuntu Server is the operating system; it does not automatically make a network file share. First connect the data disk and inspect it with lsblk -f. Mount the intended filesystem at a stable path such as /srv/storage or /srv/media. If the disk is new, partitioning and formatting it erases data; double-check the device name before making changes. For a persistent mount, use the filesystem UUID in /etc/fstab rather than a /dev/sdX device name, then test the entry with sudo mount -a before rebooting.',
					'Create separate folders for shared files, media, and backups. For this project’s media services, /srv/media/music is used by Navidrome and /srv/media by Jellyfin. Copy media you own or are allowed to use onto the NAS; these services stream files already stored there rather than downloading a media catalogue.',
					'To share files with Windows, macOS, or Linux devices on your home network, install and configure Samba. Create a Linux user for access, set a Samba password for that user, and make a named share with guest access disabled. Keep Samba available only on the trusted home network; do not expose SMB ports to the internet.'
				],
				code: 'sudo apt install samba\nsudo mkdir -p /srv/samba/shared\nsudo chown "$USER:$USER" /srv/samba/shared\nsudo smbpasswd -a "$USER"',
				paragraphsAfterCode: [
					'Add a share section to /etc/samba/smb.conf, replacing the username with your Ubuntu account:'
				],
				config: '[shared]\n    path = /srv/samba/shared\n    browseable = yes\n    read only = no\n    guest ok = no\n    valid users = <ubuntu-username>\n    create mask = 0660\n    directory mask = 0770',
				closing: 'Validate with sudo testparm, then apply it with sudo systemctl restart smbd. From Windows, open \\\\<nas-lan-address>\\shared in File Explorer. From a Linux file manager, use smb://<nas-lan-address>/shared. If a firewall is enabled, allow Samba only from your home LAN.',
				links: [['Ubuntu Samba file server guide', 'https://ubuntu.com/server/docs/how-to/samba/file-server/'], ['Ubuntu fstab and persistent mounts', 'https://wiki.ubuntu.com/Fstab']]
			},
			{
				id: 'backups',
				title: '7. Keep the NAS maintainable',
				items: [
					'Keep Ubuntu and services updated, but check release notes before major upgrades.',
					'Back up important data to a different device or location and test restoring it. A second folder on the same disk is not a backup.',
					'Use separate accounts and permissions for shared files. Do not give every household user administrative access.',
					'Keep a note of the NAS LAN address, Tailscale name, storage mount path, and where each service stores its persistent data.'
				],
				links: [['Ubuntu Server documentation', 'https://ubuntu.com/server/docs/']]
			}
		]
	},
	fr: {
		title: 'Créer un NAS avec Ubuntu Server',
		intro: 'Transformez un ordinateur inutilisé, un portable ou un petit appareil en serveur Ubuntu, connectez-vous en sécurité et partagez certains disques avec vos appareils domestiques.',
		navigation: 'Sections du guide Ubuntu Server et NAS',
		sections: [
			{
				id: 'hardware',
				title: '1. Préparer l’ordinateur et le stockage',
				paragraphs: [
					'Un ancien ordinateur peut convenir. Vérifiez l’architecture du processeur par rapport aux services souhaités. Un processeur x86 64 bits est le plus largement pris en charge ; un Raspberry Pi et d’autres appareils ARM peuvent exécuter de nombreux services, mais vérifiez la compatibilité de chaque image.',
					'Une base pratique comprend 8 Go de RAM, un petit SSD pour Ubuntu et les données des applications, ainsi qu’un disque séparé pour les fichiers et médias. 4 Go peuvent suffire pour une petite installation. Préférez Ethernet ; le Wi-Fi convient si le câblage n’est pas pratique. Gardez l’ordinateur ventilé et utilisez un onduleur si une coupure soudaine pose problème.',
					'Planifiez l’utilisation des disques avant l’installation. L’installateur Ubuntu peut effacer le disque choisi. Ne sélectionnez pas un disque contenant des fichiers à conserver. Un RAID peut améliorer la disponibilité, mais ne remplace pas une sauvegarde.'
				],
				links: [['Configuration matérielle Ubuntu Server', 'https://ubuntu.com/download/server']]
			},
			{
				id: 'download-install',
				title: '2. Télécharger Ubuntu Server et l’installer',
				paragraphs: [
					'Sur un autre ordinateur, téléchargez l’image ISO Ubuntu Server LTS actuelle depuis Ubuntu. Utilisez un outil de création de clé USB comme Rufus sous Windows ou Disques/balenaEtcher sous Linux. L’écriture de l’image efface la clé USB.',
					'Pour la première installation, branchez un écran et un clavier au serveur, insérez la clé USB et utilisez le menu de démarrage de l’ordinateur. Suivez les écrans de langue, clavier et réseau. Ethernet avec DHCP est le choix le plus simple pour commencer.',
					'Pour le stockage, choisissez le SSD prévu pour Ubuntu. Lisez attentivement le résumé des disques avant confirmation : le disque choisi sera repartitionné et ses données peuvent être effacées. Ne sélectionnez pas encore les disques de données séparés.',
					'Choisissez un nom d’hôte comme nas et créez un utilisateur normal avec un mot de passe solide. Sur l’écran SSH, sélectionnez Install OpenSSH server. Vous pouvez y importer une clé publique si vous en avez déjà une ; sinon, installez le serveur maintenant et ajoutez la clé après le premier démarrage. Terminez l’installation, retirez la clé USB lorsque demandé, puis redémarrez.'
				],
				links: [['Télécharger Ubuntu Server', 'https://ubuntu.com/download/server'], ['Guide officiel d’installation', 'https://ubuntu.com/tutorials/install-ubuntu-server'], ['Référence d’installation Ubuntu Server', 'https://ubuntu.com/server/docs/installation/']]
			},
			{
				id: 'first-boot',
				title: '3. Relier le serveur au routeur et le mettre à jour',
				paragraphs: [
					'Reliez le serveur au routeur par Ethernet si possible. Pour le Wi-Fi, configurez-le pendant l’installation ou consultez le guide Netplan d’Ubuntu Server. Dans le routeur, créez une réservation DHCP pour que l’adresse locale du serveur reste stable. C’est souvent plus simple que de définir une adresse statique sur le serveur.',
					'Connectez-vous à la console après le redémarrage. Vérifiez son adresse, puis installez les mises à jour :'
				],
				code: 'hostname -I\nsudo apt update\nsudo apt full-upgrade',
				paragraphsAfterCode: [
					'Notez l’adresse locale affichée par hostname -I, par exemple 192.168.1.40. Depuis un autre ordinateur du réseau domestique, vérifiez que le serveur répond à cette adresse avant de configurer l’accès distant.'
				],
				links: [['Réseau et Netplan Ubuntu Server', 'https://ubuntu.com/server/docs/configuring-networks/']]
			},
			{
				id: 'ssh-keys',
				title: '4. Configurer les clés SSH depuis votre ordinateur',
				paragraphs: [
					'SSH fournit un terminal sur le serveur sans écran. Gardez la clé privée sur votre ordinateur. Copiez uniquement la clé publique sur le serveur. Si OpenSSH n’a pas été sélectionné pendant l’installation, installez-le depuis la console du serveur avec les commandes suivantes.'
				],
				code: 'sudo apt install openssh-server\nsudo systemctl enable --now ssh',
				items: [
					'Sous Linux ou macOS, créez une clé sur l’ordinateur client avec ssh-keygen -t ed25519 -C "nas". Acceptez l’emplacement proposé et choisissez une phrase secrète. Lancez ensuite ssh-copy-id <utilisateur>@<adresse-lan-nas> ; le mot de passe Ubuntu sera demandé une fois pour installer la clé publique.',
					'Sous Windows PowerShell, créez la clé avec ssh-keygen -t ed25519 -C "nas". Lancez ensuite Get-Content "$env:USERPROFILE\\.ssh\\id_ed25519.pub" | ssh <utilisateur>@<adresse-lan-nas> "umask 077; mkdir -p ~/.ssh; cat >> ~/.ssh/authorized_keys". Le mot de passe Ubuntu sera également demandé une fois.',
					'Testez depuis le client avec ssh <utilisateur>@<adresse-lan-nas>. À la première connexion, vérifiez l’empreinte de la clé hôte du serveur. Comparez-la à celle de la console si vous souhaitez la vérifier. Ne copiez pas id_ed25519, la clé privée, sur le NAS et ne la partagez pas.'
				],
				links: [['Guide OpenSSH Ubuntu', 'https://ubuntu.com/server/docs/service-openssh/']]
			},
			{
				id: 'remote-ssh',
				title: '5. Se connecter depuis l’extérieur',
				paragraphs: [
					'Pour SSH à distance, placez le NAS et votre ordinateur personnel sur un VPN privé comme Tailscale. Installez Tailscale sur Ubuntu et sur l’ordinateur que vous emportez, connectez les deux au même tailnet et approuvez le NAS dans la console si l’approbation des appareils est activée. Tailscale attribue une adresse privée et peut fournir un nom MagicDNS.',
					'À l’extérieur, connectez-vous avec ssh <utilisateur>@<nom-magicdns-nas> ou ssh <utilisateur>@<ip-tailscale-nas>. Utilisez la même configuration de clé SSH que sur le réseau domestique. Pour le conteneur Tailscale proposé par ce tableau de bord, suivez le guide de ce service et vérifiez que SSH vers l’hôte Ubuntu fonctionne sur le tailnet.',
					'Évitez de rediriger le port 22 du routeur vers Internet pour l’accès distant. Si vous activez le pare-feu Ubuntu, autorisez le chemin SSH prévu avant de l’activer, puis testez une seconde connexion avant de fermer la première. Les ACL Tailscale contrôlent les appareils du tailnet autorisés à se connecter.'
				],
				links: [['Installer Tailscale sous Linux', 'https://tailscale.com/docs/install/linux'], ['Connecter des appareils avec Tailscale', 'https://tailscale.com/docs/how-to/connect-to-devices'], ['Guide du pare-feu Ubuntu', 'https://ubuntu.com/os/docs/latest/how-to/security/firewalls/']]
			},
			{
				id: 'nas-storage',
				title: '6. Ajouter du stockage et en faire un serveur de fichiers',
				paragraphs: [
					'Ubuntu Server est le système d’exploitation ; il ne crée pas automatiquement un partage réseau. Branchez le disque de données et inspectez-le avec lsblk -f. Montez le système de fichiers voulu à un chemin stable comme /srv/storage ou /srv/media. Si le disque est neuf, le partitionnement et le formatage effacent les données ; vérifiez le nom du périphérique avant toute modification. Pour un montage persistant, utilisez l’UUID du système de fichiers dans /etc/fstab plutôt qu’un nom /dev/sdX, puis testez avec sudo mount -a avant de redémarrer.',
					'Créez des dossiers séparés pour les fichiers partagés, les médias et les sauvegardes. Les services multimédias de ce projet utilisent /srv/media/music pour Navidrome et /srv/media pour Jellyfin. Copiez sur le NAS les médias que vous possédez ou que vous avez le droit d’utiliser ; ces services diffusent les fichiers déjà présents et ne téléchargent pas de catalogue multimédia.',
					'Pour partager des fichiers avec des appareils Windows, macOS ou Linux sur le réseau domestique, installez et configurez Samba. Créez un utilisateur Linux, définissez son mot de passe Samba et configurez un partage nommé sans accès invité. Gardez Samba limité au réseau domestique de confiance ; n’exposez pas ses ports sur Internet.'
				],
				code: 'sudo apt install samba\nsudo mkdir -p /srv/samba/shared\nsudo chown "$USER:$USER" /srv/samba/shared\nsudo smbpasswd -a "$USER"',
				paragraphsAfterCode: [
					'Ajoutez une section de partage dans /etc/samba/smb.conf en remplaçant le nom d’utilisateur :'
				],
				config: '[shared]\n    path = /srv/samba/shared\n    browseable = yes\n    read only = no\n    guest ok = no\n    valid users = <nom-utilisateur-ubuntu>\n    create mask = 0660\n    directory mask = 0770',
				closing: 'Vérifiez avec sudo testparm, puis appliquez avec sudo systemctl restart smbd. Sous Windows, ouvrez \\\\<adresse-lan-nas>\\shared dans l’Explorateur. Dans un gestionnaire de fichiers Linux, utilisez smb://<adresse-lan-nas>/shared. Si un pare-feu est activé, autorisez Samba uniquement depuis le sous-réseau domestique.',
				links: [['Guide Ubuntu du serveur de fichiers Samba', 'https://ubuntu.com/server/docs/how-to/samba/file-server/'], ['fstab et montages persistants Ubuntu', 'https://wiki.ubuntu.com/Fstab']]
			},
			{
				id: 'backups',
				title: '7. Garder le NAS facile à maintenir',
				items: [
					'Mettez Ubuntu et les services à jour, en lisant les notes de version avant les mises à niveau majeures.',
					'Sauvegardez les données importantes sur un autre appareil ou lieu et testez la restauration. Un second dossier sur le même disque n’est pas une sauvegarde.',
					'Utilisez des comptes et droits distincts pour les fichiers partagés. Ne donnez pas les droits administrateur à tous les utilisateurs du foyer.',
					'Notez l’adresse LAN du NAS, son nom Tailscale, le chemin de montage des disques et l’emplacement des données persistantes de chaque service.'
				],
				links: [['Documentation Ubuntu Server', 'https://ubuntu.com/server/docs/']]
			}
		]
	}
};
