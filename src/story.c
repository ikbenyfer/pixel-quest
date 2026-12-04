/* Story: dialogues for every world, recurring characters, bosses, finale and epilogue */
static const char *SPK_NAMES[SPK_N] = {"", "Kael", "Lumi", "Malgrath", "Fenn", "Halvard", "Ignis", "Koningin Nerea", "De Oerboom", "Frostfang", "Inferno Golem", "Stormwing", "Leviathan", "Schaduwridder", "Chronos Engine", "Oma Mara"};
static const u32 SPK_COL[SPK_N] = {0, C(0xff9a5a), C(0x9af0ff), C(0xc47aff), C(0xffa040), C(0x8ab8ff), C(0xff7a5a), C(0x6ae0d0), C(0x8af06a), C(0xc8e8ff), C(0xffb02e), C(0xd8e4ff), C(0x6ad8e8), C(0xb07af0), C(0xf4d47a), C(0xd8d0b0)};
#define DLG(name, ...) static const Line name##_l[] = {__VA_ARGS__}; static const Dialog name = {name##_l, (int)(sizeof(name##_l) / sizeof(Line))};
#define K SPK_KAEL,
#define LU SPK_LUMI,

/* ---------- intro (village) ---------- */
DLG(d_village,
    {SPK_MARA, "Kael! Hoe vaak heb ik je gezegd dat je niet bij de oude tempel moet spelen?"},
    {K "Ik zag iets glinsteren tussen de stenen, oma Mara. Kijk!"},
    {SPK_MARA, "Bij de Bewakers... Dat is een lichtkristal. Het laatste dat nog brandt."},
    {SPK_MARA, "Overal gaat het licht uit, jongen. Het woud wordt grijs. De beek stroomt niet meer."},
    {SPK_MARA, "Neem het mee. Het koos jou - dat voel ik in mijn oude botten."},
    {K "Mij? Ik ben gewoon Kael. Ik kan niet eens een kip vangen."},
    {SPK_MARA, "Helden worden niet geboren, Kael. Ze beginnen gewoon met lopen. Ga nu."})

/* ---------- world 1 ---------- */
DLG(d_meet,
    {LU "Wacht! Jij kunt me horen?"},
    {K "Wie zei dat?"},
    {LU "Mijn naam is Lumi. En als je niet snel iets doet, bestaat deze wereld binnenkort niet meer."},
    {K "En waarom zou ik je helpen?"},
    {LU "Omdat jij het laatste lichtkristal draagt. Jij bent onze laatste hoop."},
    {K "Dit steentje? Oma Mara zei al dat het belangrijk was, maar..."},
    {LU "Dat 'steentje' is het hart van Aetheria. Acht krachten zijn gestolen en over acht werelden verspreid."},
    {LU "Zonder hen valt alles uit elkaar. Ik voel de Natuurkracht hier ergens in het Smaragdwoud."},
    {K "...Oké. Ik doe het. Maar als ik doodga, ben jij het eerst die het hoort."},
    {LU "Afgesproken! Springen doe je met [SPATIE], slaan met je kristalzwaard met [X]. Op vijanden springen werkt ook!"})
DLG(d_w1p,
    {LU "De Natuurkracht! Hij herkent je, Kael."},
    {K "Het voelt alsof het hele woud door mijn benen stroomt!"},
    {LU "Dat is NATURE DASH. Druk op [SHIFT] voor een supersnelle dash - ook in de lucht."},
    {LU "Gebarsten muren met een groene rune breek je er zo doorheen. En brede ravijnen spring je over."},
    {K "Geweldig. Wat staat er nog meer in de handleiding?"},
    {LU "Er is geen handleiding."},
    {K "Jammer."})
DLG(d_w1l2, {LU "Mossige Paden. Pas op voor de gebarsten muren - die kun je nu wegdashen!"}, {K "Gewoon ertegenaan rennen? Dat is mijn favoriete strategie."})
DLG(d_w1l3,
    {LU "Het is donker in de Glimwormgrotten. Blijf dicht bij me, ik geef licht."},
    {K "Ik dacht dat jij bang was in het donker."},
    {LU "Ik BEN het licht. Ik ben nergens bang voor."},
    {LU "...behalve misschien voor vleermuizen."})
DLG(d_w1l4,
    {K "Wat zijn dit voor ruïnes?"},
    {LU "Ooit stond hier een heiligdom van de Bewakers - de beschermers van de acht krachten."},
    {K "Wat is er met ze gebeurd?"},
    {LU "...Dat vertel ik je later. Zoek naar geheime gangen, deze ruïnes zitten er vol mee."})
DLG(d_w1bi,
    {SPK_TREANT, "WIE... VERSTOORT... HET HART VAN HET WOUD?"},
    {K "We komen de Natuurkracht niet stelen! We willen hem redden!"},
    {SPK_TREANT, "MALGRATH... BELOOFDE... EEUWIGE GROEI... MAAR HIJ GAF ME... DUISTERNIS..."},
    {LU "Zijn geest is vergiftigd door schaduw! Kael, je moet hem bevrijden!"},
    {LU "Zijn schors is te hard. Wacht tot zijn kern opengaat en dash erin!"},
    {K "Sorry, grote boom. Dit gaat een beetje pijn doen."})
DLG(d_w1bo,
    {SPK_TREANT, "Het... licht... Ik zie weer helder. Dank je, kleine held."},
    {SPK_TREANT, "Malgrath kwam hier met de krachten in zijn handen. Hij huilde, wist je dat? Een schaduwkoning die huilde."},
    {K "Waarom zou hij huilen?"},
    {SPK_TREANT, "Dat moet je hem zelf vragen. Ga. Het Bevroren Koninkrijk wacht op je."},
    {K "Lumi? Alles goed? Je bent zo stil."},
    {LU "Ja. Ja hoor. Laten we gaan."})

/* ---------- world 2 ---------- */
DLG(d_w2l1,
    {K "B-b-brr! Waarom heb ik geen jas meegenomen?"},
    {LU "Je hebt geen jas."},
    {K "Precies mijn punt."},
    {LU "Pas op voor het ijswater, het is zo koud dat het pijn doet. En de grond is spiegelglad!"})
DLG(d_w2p,
    {LU "De IJskracht! ICE CONTROL is van jou."},
    {LU "Druk op [C] om een ijsscherf te schieten. Hij bevriest water en verandert vijanden in ijsblokken."},
    {K "IJsblokken waar ik op kan staan?"},
    {LU "Precies! En [OMLAAG] + [C] in de lucht maakt een ijsplatform onder je voeten."},
    {LU "Wissel van kracht met [Q] en [E] of met de cijfertoetsen. Nature Dash blijft gewoon van jou - krachten verdwijnen nooit."},
    {K "Ik verzamel ze dus allemaal. Als stickers."},
    {LU "...Als stickers, ja."})
DLG(d_w2l3, {LU "Een sneeuwstorm! De wind duwt je steeds terug. Hou vol, Kael!"}, {K "Ik voel mijn neus niet meer. Heb ik nog een neus?"}, {LU "Je hebt nog een neus."})
DLG(d_w2bi,
    {SPK_FROSTFANG, "GRRRRAAAAH..."},
    {K "Kapitein Halvard? Ben jij dat daarbinnen?"},
    {SPK_FROSTFANG, "...ben... vergeten... wie... ik... was... BESCHERM... DE... TROON..."},
    {LU "Malgrath heeft hem veranderd! Zijn vacht is te dik voor je zwaard."},
    {LU "Laat hem tegen de muur rennen. Als hij versuft is, bevries hem met IJs - dan is hij kwetsbaar!"})
DLG(d_w2bo,
    {SPK_HALVARD, "Waar... ben ik? Mijn hoofd. Alsof er een ijsberg op heeft gezeten."},
    {K "Je was een ijsbeest. Een behoorlijk enge."},
    {SPK_HALVARD, "Malgrath. Ik herinner me hem. Hij vroeg om de IJskracht - eerst nog beleefd."},
    {SPK_HALVARD, "Toen ik weigerde, werd zijn blik zo... wanhopig. Daarna weet ik niets meer."},
    {SPK_HALVARD, "Jongen, ik sta bij je in het krijt. Als je me nodig hebt, zal Halvard er zijn."},
    {LU "(zachtjes) Wanhopig... Oh, Malgrath."})

/* ---------- world 3 ---------- */
DLG(d_w3p,
    {LU "De Vlamkracht! FLAME BURST schiet vuurballen met [C]."},
    {LU "Vuur verbrandt doornige barricades en steekt fakkels aan die vergrendelde poorten openen."},
    {K "Eindelijk iets warms! Na dat ijs ga ik hier een week blijven zitten."},
    {LU "In een vulkaan?"},
    {K "...Misschien een dagje dan."})
DLG(d_w3bi,
    {SPK_GOLEM, "INDRINGER. DE SMIDSE IS GESLOTEN. BEVEL VAN MALGRATH."},
    {K "Een gezellig praatje zit er zeker niet in?"},
    {SPK_GOLEM, "PRAATJES. ZIJN. BRANDBAAR."},
    {LU "Hij gloeit te heet om te raken. Koel zijn pantser af met IJs - en geef hem dan een thermische schok met Vuur!"})
DLG(d_w3bo,
    {SPK_GOLEM, "KOELING... GEDETECTEERD. SYSTEEM... HERSTART."},
    {SPK_GOLEM, "Ik werd gebouwd... om te beschermen. Niet om te vernietigen."},
    {SPK_IGNIS, "Goed gedaan, jongen. Weet je welk bevel Malgrath deze golem gaf?"},
    {SPK_IGNIS, "'Laat niemand de krachten nemen. Niemand. Ook mij niet.'"},
    {K "Ook hemzelf niet? Waarom zou hij dat zeggen?"},
    {SPK_IGNIS, "Omdat hij bang was voor wat hij zou worden."})

/* ---------- world 4 ---------- */
DLG(d_w4l1,
    {K "We staan... boven de wolken!"},
    {LU "Kijk niet naar beneden."},
    {K "Waarom zeg je dat altijd? Nu MOET ik kijken."},
    {K "...Oké. Dat was een fout."})
DLG(d_w4p,
    {LU "De Windkracht! WIND GLIDE maakt je zo licht als een veer."},
    {LU "Druk in de lucht nog eens op springen voor een dubbele sprong. Houd springen ingedrukt om te zweven."},
    {LU "In windstromen stijg je zwevend op. En [C] geeft je een krachtige windstoot omhoog."},
    {K "Ik kan vliegen! Nou ja. Elegant vallen."},
    {LU "Elegant? Ik heb je zien landen, Kael."})
DLG(d_w4bi,
    {SPK_STORMWING, "KRAAAAA! Kleine vleugelloze! MIJN hemel! MIJN wind!"},
    {K "JOUW wind? Die hoort bij heel Aetheria!"},
    {SPK_STORMWING, "Malgrath gaf mij de storm. Ik geef hem aan NIEMAND!"},
    {LU "Hij vliegt hoog. Gebruik de windstromen aan de zijkanten, of schiet hem uit de lucht!"},
    {LU "Als hij op de grond duikt, zit hij even vast - dan doen je aanvallen dubbel pijn!"})
DLG(d_w4bo,
    {SPK_STORMWING, "...De wolken zijn weer zacht. Ik was zo boos. Zo lang."},
    {SPK_STORMWING, "Malgrath wilde de acht krachten bij elkaar brengen. Niet om te heersen. Om iets af te sluiten."},
    {K "Afsluiten? Wat dan?"},
    {SPK_STORMWING, "Het Niets. De honger tussen de sterren."},
    {LU "Kael... we moeten verder."})

/* ---------- world 5 ---------- */
DLG(d_w5l1, {LU "Het Gezonken Koninkrijk. Zonder Waterkracht raak je onder water snel buiten adem."}, {LU "Pak de luchtbellen als je adem bijna op is!"}, {K "Gelukkig kan ik mijn adem lang inhouden. Zeker... vijf seconden."})
DLG(d_w5p,
    {LU "De Waterkracht! Met WATER MASTERY zwem je supersnel en heb je onder water geen adem meer nodig."},
    {LU "In het water geeft [C] je een stroomstoot in elke richting. Op het land maakt [C] een waterschild dat één aanval tegenhoudt."},
    {K "Lumi... wat bedoelde de koningin? Leerling van wie?"},
    {LU "...Ik vertel het je. Snel. Beloofd."})
DLG(d_w5l3,
    {LU "Kael. Ik moet je iets vertellen, voordat we dieper gaan."},
    {LU "Ik ken Malgrath. Ik ken hem al heel, heel lang."},
    {K "Wat? Waarom zei je dat niet eerder?"},
    {LU "Omdat ik bang was dat je me dan niet meer zou vertrouwen."},
    {K "Lumi. Je hebt me door een woud, een sneeuwstorm, een vulkaan en de lucht geloodst."},
    {K "Ik vertrouw je. Punt."},
    {LU "...Dank je, Kael."})
DLG(d_w5bi,
    {SPK_NEREA, "De Leviathan bewaakte ooit mijn stad. Malgrath heeft zijn geest verduisterd!"},
    {SPK_LEVIATHAN, "GRROOOOOOOOOOOOM..."},
    {LU "Hij is snel! Ontwijk zijn uitval - daarna is hij moe en ligt zijn oog bloot!"},
    {LU "Zijn inktspuug kun je tegenhouden met je waterschild."})
DLG(d_w5bo,
    {SPK_NEREA, "Mijn stad... ontwaakt. Hoor je dat? Mijn volk zingt weer."},
    {SPK_NEREA, "Kleine Lumi. Het is tijd dat je de waarheid vertelt."},
    {LU "Malgrath... hij was de Bewaker van het Licht. En ik was zijn leerling."},
    {LU "Hij leerde me stralen. Hij las me verhalen voor over de sterren. Hij was als een vader voor me."},
    {K "Maar waarom heeft hij dan dit allemaal gedaan?"},
    {LU "Dat weet ik niet. Maar ik wil het weten. Ik MOET het weten."})

/* ---------- world 6 ---------- */
DLG(d_w6l1, {K "Ik zie geen hand voor ogen."}, {LU "Dit is het Schaduwrijk. Malgraths... thuis."}, {LU "Blijf in mijn licht, Kael."})
DLG(d_w6p,
    {LU "De Schaduwkracht. Met SHADOW SHIFT [C] word je even één met de schaduw."},
    {LU "Je loopt door paarse schaduwmuren, staat op schaduwplatforms, en vijanden zien je niet."},
    {K "Het voelt koud. En verdrietig."},
    {LU "Zo voelde Malgrath zich, denk ik. Al heel lang."})
DLG(d_w6bi,
    {SPK_SKNIGHT, "Wie betreedt de herinneringen van de Bewaker?"},
    {K "Wie ben jij?"},
    {SPK_SKNIGHT, "Ik ben wat hij achterliet. Zijn eed. Zijn plicht. Zijn schaduw."},
    {SPK_SKNIGHT, "Hij zwoer het kleine licht te beschermen. Ik bewaak die eed - zelfs tegen jou."},
    {LU "Hij is pure schaduw! Gebruik Shadow Shift om hem te kunnen raken. Zijn klonen verdwijnen bij één klap."})
DLG(d_w6bo,
    {SPK_SKNIGHT, "Kleine Lumi... wat ben je gegroeid."},
    {LU "Jij... jij bent een stukje van hem, of niet?"},
    {SPK_SKNIGHT, "Het deel dat zich jou herinnert. Hij scheurde mij af, zodat de duisternis mij niet zou krijgen."},
    {SPK_SKNIGHT, "Alles wat hij deed, deed hij voor jou. Voor iedereen. Vergeet dat niet."},
    {LU "..."},
    {K "Lumi..."},
    {LU "Het gaat wel. Het gaat... nee. Het gaat niet. Maar we gaan door."})

/* ---------- world 7 ---------- */
DLG(d_w7p,
    {LU "De Tijdkracht! Met TIME CONTROL [C] staan bewegende platforms, pletters en zagen stil."},
    {LU "Vijanden en hun aanvallen worden heel traag. Gebruik het slim - het moet even opladen."},
    {K "Dus ik kan eindelijk op tijd komen?"},
    {LU "Ik ga daar niet op reageren."})
DLG(d_w7l4,
    {LU "De Grote Uurwerkzaal. Hier heb je alles nodig wat je hebt geleerd."},
    {LU "IJs om water te bevriezen, Dash om muren te breken, Wind om omhoog te zweven en Tijd om de pletters stil te zetten!"},
    {K "Een examen? Niemand zei dat er een examen was!"})
DLG(d_w7bi,
    {SPK_CHRONOS, "TIK. TAK. BEREKENING VOLTOOID. KANS OP OVERWINNING VOOR INDRINGER: 0,0001 PROCENT."},
    {K "Dus er is een kans!"},
    {SPK_CHRONOS, "...HERBEREKENEN."},
    {LU "Pas op voor de slinger en de wijzerlaser! Zijn kern ligt alleen open als je de tijd stilzet!"})
DLG(d_w7bo,
    {SPK_CHRONOS, "TIJDLIJN... HERSTELD. AFSPELEN: LAATSTE OPNAME VAN DE BEWAKER."},
    {SPK_MALGRATH, "Als iemand dit hoort: ik heb gefaald. De krachten breken mij."},
    {SPK_MALGRATH, "Ik kan het Niets niet alleen tegenhouden. Het fluistert. Het belooft. Het liegt."},
    {SPK_MALGRATH, "Zorg voor Lumi. Zeg haar... dat het me spijt."},
    {LU "Hij dacht aan mij. Zelfs toen."},
    {K "Dan gaan we hem redden. Hem én Aetheria."})

/* ---------- world 8 ---------- */
DLG(d_w8l1, {LU "De Leegtecitadel. Hier is Malgrath."}, {K "Lumi, wat er ook gebeurt..."}, {LU "Ik weet het. Ik ook."})
DLG(d_w8p,
    {LU "Het Licht van Aetheria... de laatste kracht. LIGHT ASCENSION."},
    {LU "Met [C] schiet je een lichtstraal die leegtebarrières breekt en verborgen gouden platforms zichtbaar maakt."},
    {LU "En voel je het? Nu je alle acht krachten hebt, resoneren ze met elkaar."},
    {LU "Vul je meter met munten en treffers. Als hij vol is: druk [V] voor de AETHER NOVA - alle acht krachten tegelijk!"},
    {K "Alle acht samen. Zoals ze bedoeld waren."})
DLG(d_w8bi,
    {SPK_MALGRATH, "Dus. Het kleine licht heeft een kampioen gevonden."},
    {LU "Meester."},
    {SPK_MALGRATH, "Noem me niet zo. Die man bestaat niet meer."},
    {K "Ik weet waarom je het deed. Het Niets. Je wilde ons beschermen."},
    {SPK_MALGRATH, "Beschermen? Kijk om je heen, jongen! Ik heb de wereld gebroken om haar te redden!"},
    {SPK_MALGRATH, "Geef mij het laatste kristal. Laat mij afmaken waar ik aan begon."},
    {K "Nee. Jij probeerde het alleen. Daarom faalde je."},
    {K "Wij doen het samen."},
    {SPK_MALGRATH, "Dan zal ik je moeten breken. Net als al het andere."},
    {LU "Kael! Zijn schaduwschild breekt alleen door Licht. Daarna heb je al je krachten nodig!"})
DLG(d_finale,
    {SPK_MALGRATH, "...Het licht. Het is zo lang geleden dat ik het voelde."},
    {LU "Meester!"},
    {SPK_MALGRATH, "Lumi. Kleine Lumi. Je straalt helderder dan ik ooit deed."},
    {SPK_MALGRATH, "Het spijt me. Van alles. De krachten fluisterden dat ik sterk genoeg was. Alleen."},
    {SPK_MALGRATH, "Dat ik niemand nodig had. Dat ik niemand mocht vertrouwen."},
    {K "Ze logen."},
    {SPK_MALGRATH, "Ja. Jij hebt het bewezen. Acht krachten... en een hart dat niet alleen staat."},
    {SPK_MALGRATH, "Maar het Niets komt nog steeds. Ik voel het, achter de sterren. Het is hongerig."},
    {K "Dan sluiten we het af. Nu. Met de krachten zoals ze bedoeld waren."},
    {LU "Met z'n allen."},
    {SPK_MALGRATH, "...Dan help ik jullie. Nog één keer. Als Bewaker."},
    {SPK_MALGRATH, "Kael. Hef het kristal."})

/* ---------- NPC dialogues (indexed by level.c NPC_TABLE) ---------- */
DLG(n0,
    {SPK_FENN, "Wow wow WOW! Een mens! Met een lichtgeest! Niet slaan, ik ben maar een handelaar!"},
    {K "Rustig maar. Wie ben jij?"},
    {SPK_FENN, "Fenn! Vos, handelaar, avonturier en... vooral handelaar. Sinds die Schaduwkoning de krachten stal, loopt de handel slecht."},
    {SPK_FENN, "Vind je munten? Kom langs bij mijn winkel op de wereldkaart. Extra hartjes, zeer voordelig. Bijna eerlijk!"},
    {LU "Bijna?"},
    {SPK_FENN, "Ik ben een vos. Ik doe mijn best."})
DLG(n1,
    {SPK_FENN, "Brrr! Kael! Jij hier ook? Ik verkoop ijsjes. Niemand wil ijsjes. Snap ik niet."},
    {SPK_FENN, "Weet je wat ik hoorde? Kapitein Halvard, de dapperste wachter van het koninkrijk, verdween toen Malgrath kwam."},
    {SPK_FENN, "En nu loopt er een gigantisch ijsbeest door de troonzaal. Toeval? Ik denk het niet."},
    {LU "Malgrath verandert mensen... Arme Halvard."})
DLG(n2,
    {SPK_FENN, "Een verlaten kasteel! Weet je hoeveel antiek hier ligt?"},
    {SPK_FENN, "Niet dat ik iets meeneem hoor. Ik leen het. Voor altijd."},
    {K "Dat heet stelen, Fenn."},
    {SPK_FENN, "Dat heet ZAKENDOEN, Kael."})
DLG(n3,
    {SPK_IGNIS, "Ha! Een jongen met een lichtkristal. Dat heb ik in driehonderd jaar niet meer gezien."},
    {K "Driehonderd jaar?!"},
    {SPK_IGNIS, "Ik ben Ignis, hoeder van het Vuur. Of van wat ervan over is."},
    {SPK_IGNIS, "Zeg eens, jongen. Weet je wie Malgrath werkelijk is?"},
    {K "Een gemene koning van schaduw?"},
    {SPK_IGNIS, "Ooit was hij een Bewaker. De beste van ons allemaal. Hij beschermde Aetheria met zijn leven."},
    {K "...Wat?"},
    {SPK_IGNIS, "Ga. Zoek de Vlamkracht. Dan praten we verder."})
DLG(n4,
    {SPK_FENN, "Niet. Kijken. Naar. Mijn. Staart."},
    {K "Fenn, je staart staat in brand."},
    {SPK_FENN, "IK ZEI NIET KIJKEN!"},
    {LU "Er is een lavapoel vlak bij je..."},
    {SPK_FENN, "...Oké, één keer kort dippen. Puur zakelijk."})
DLG(n5,
    {SPK_HALVARD, "Kael! Ik heb je spoor gevolgd. De wind hier fluistert oude verhalen."},
    {SPK_HALVARD, "Deze tempels zijn gebouwd door alle acht Bewakers samen. Kijk naar de muren: acht symbolen, één cirkel."},
    {K "Alsof de krachten bedoeld waren om samen te werken."},
    {SPK_HALVARD, "Precies. Apart zijn ze sterk. Samen... onstuitbaar."})
DLG(n6,
    {SPK_FENN, "Kijk! Mijn nieuwste uitvinding: de vliegende hoed!"},
    {K "Hij vliegt niet."},
    {SPK_FENN, "Hij vliegt NOG niet. Dat is een groot verschil. Investeerders gezocht!"})
DLG(n7,
    {SPK_NEREA, "Welkom, landbewoner, in wat over is van Thalassa."},
    {SPK_NEREA, "Mijn rijk zonk toen de Waterkracht werd weggenomen. Mijn volk slaapt nu in de diepte."},
    {K "Wij halen hem terug, majesteit. Dat beloof ik."},
    {SPK_NEREA, "En jij, kleine lichtgeest... ik ken jou. Jij was de leerling van..."},
    {LU "Niet nu. Alstublieft."},
    {SPK_NEREA, "...Zoals je wilt, kind."})
DLG(n8, {SPK_FENN, "Blub. Blub blub."}, {K "Fenn, je hebt een duikhelm op. Ik versta je niet."}, {SPK_FENN, "BLUB. (Ik verkoop nu duikhelmen. Goedkoop. Lekt maar een beetje.)"})
DLG(n9,
    {SPK_HALVARD, "Ik heb je beloofd dat ik er zou zijn. Hier ben ik."},
    {SPK_HALVARD, "Deze plek... ik hoor stemmen in de muren. Herinneringen aan wie Malgrath vroeger was."},
    {K "Wat zeggen ze?"},
    {SPK_HALVARD, "'Ik zal haar beschermen. Wat er ook gebeurt.' Steeds opnieuw."},
    {LU "..."})
DLG(n10, {SPK_FENN, "Ik ben niet bang. Dit is mijn dappere gezicht."}, {K "Het lijkt precies op je bange gezicht."}, {SPK_FENN, "Ze zijn familie van elkaar. Dat zie je soms."})
DLG(n11,
    {SPK_IGNIS, "Jongen! Ik heb de tijd getrotseerd om hier te komen. Letterlijk - die tandwielen zijn levensgevaarlijk."},
    {SPK_IGNIS, "In deze machine zag Malgrath de toekomst. Hij zag het Niets komen - een honger die hele werelden opeet."},
    {SPK_IGNIS, "Hij wilde de acht krachten samenvoegen tot één schild. Maar hij probeerde het alleen."},
    {K "En dat lukte niet."},
    {SPK_IGNIS, "Eén hart kan geen acht krachten dragen. Het brak hem. Het maakte hem tot wat hij nu is."})
DLG(n12, {SPK_FENN, "Tijd is geld, zeggen ze! Dus ik verkoop klokken."}, {LU "Ze lopen allemaal achter."}, {SPK_FENN, "Net als mijn zaken. Het is een thema."})
DLG(n13,
    {SPK_HALVARD, "Daar ben je. De laatste poort."},
    {SPK_HALVARD, "Ik ga niet weg, jongen. Ik bewaak je rug. Ga jij maar vooruit."},
    {K "Dank je, Halvard. Voor alles."})
DLG(n14, {SPK_NEREA, "Mijn volk zingt voor jou, Kael. Het lied van de zee draagt je verder."}, {SPK_NEREA, "En Lumi... wat er ook gebeurt: hij heeft altijd van je gehouden."})
DLG(n15,
    {SPK_FENN, "Ik heb mijn winkel gesloten. Voor vandaag. Want... nou ja."},
    {SPK_FENN, "Succes, vriend. Echt."},
    {K "Fenn, ben je aan het huilen?"},
    {SPK_FENN, "Het is stof. Leegtestof. Het is hier heel stoffig."})
DLG(n16, {SPK_FENN, "Psst! Deze ruïnes zitten vol geheime kamers."}, {SPK_FENN, "Kijk goed naar muren die er... verdacht muurachtig uitzien. En naar grond die net iets te verleidelijk is."})
DLG(n17,
    {SPK_IGNIS, "De acht Bewakers. Malgrath was hun leider."},
    {SPK_IGNIS, "Op een dag begon hij te dromen. Nachtmerries over iets dat van buiten de wereld kwam."},
    {SPK_IGNIS, "We lachten hem uit. Dat... is iets wat ik mezelf nooit zal vergeven."},
    {LU "..."})
static const Dialog *NPC_DLG[18] = {&n0, &n1, &n2, &n3, &n4, &n5, &n6, &n7, &n8, &n9, &n10, &n11, &n12, &n13, &n14, &n15, &n16, &n17};
static const Dialog *DLG_START[8][5] = {
    {&d_meet, &d_w1l2, &d_w1l3, &d_w1l4, 0}, {&d_w2l1, 0, &d_w2l3, 0, 0}, {0, 0, 0, 0, 0}, {&d_w4l1, 0, 0, 0, 0},
    {&d_w5l1, 0, &d_w5l3, 0, 0}, {&d_w6l1, 0, 0, 0, 0}, {0, 0, 0, &d_w7l4, 0}, {&d_w8l1, 0, 0, 0, 0}};
static const Dialog *DLG_POWER[8] = {&d_w1p, &d_w2p, &d_w3p, &d_w4p, &d_w5p, &d_w6p, &d_w7p, &d_w8p};
static const Dialog *DLG_BOSS_IN[8] = {&d_w1bi, &d_w2bi, &d_w3bi, &d_w4bi, &d_w5bi, &d_w6bi, &d_w7bi, &d_w8bi};
static const Dialog *DLG_BOSS_OUT[8] = {&d_w1bo, &d_w2bo, &d_w3bo, &d_w4bo, &d_w5bo, &d_w6bo, &d_w7bo, &d_finale};

/* ---------- cutscene slides ---------- */
typedef struct { int scene; const char *text; } Slide;
static const Slide INTRO[] = {
    {0, "Lang geleden werd de wereld Aetheria beschermd door acht magische krachten."},
    {0, "Samen vormden zij het Licht van Aetheria: Natuur, IJs, Vuur, Wind, Water, Schaduw, Tijd en Licht."},
    {1, "Acht Bewakers waakten over de krachten in de Kristallen Tempel. Eeuwenlang heerste er vrede."},
    {2, "Toen kwam Malgrath, de Schaduwkoning. Hij wilde alle acht krachten bezitten om de wereld naar zijn wil te veranderen."},
    {3, "Hij verwoestte de Kristallen Tempel en verspreidde de acht krachten over acht verschillende werelden."},
    {4, "Aetheria begon uit elkaar te vallen. Bossen stierven. Oceanen veranderden. Zelfs de tijd raakte verstoord."},
    {5, "In het dorpje Lindewei, aan de rand van het Smaragdwoud, woonde een jonge avonturier genaamd Kael..."},
};
static const Slide ENDING[] = {
    {6, "Kael hief het lichtkristal. De acht krachten stroomden samen: groen, ijs, vuur, wind, water, schaduw, tijd en licht."},
    {6, "Malgrath legde zijn hand op die van Kael. 'Dit is hoe het altijd had moeten zijn.'"},
    {7, "Een straal van puur licht schoot door de hemel en sloot de scheur naar het Niets. Voorgoed."},
    {8, "Toen het licht vervaagde, was Malgrath verdwenen. Alleen een warme gloed bleef achter - en een glimlach in Lumi's hart."},
    {9, "De bossen werden weer groen. Het ijs smolt in de lente. De zee begon weer te zingen."},
    {10, "Halvard werd kapitein van een nieuwe wacht. Ignis bouwde de Kristallen Tempel steen voor steen opnieuw op."},
    {10, "Koningin Nerea's stad rees op uit de golven. En Fenn opende de grootste winkel van Aetheria. De prijzen zijn nog steeds 'bijna eerlijk'."},
    {11, "En Kael en Lumi? Zij werden de nieuwe Bewakers van Aetheria. Niet alleen - maar samen."},
};
#define N_INTRO ((int)(sizeof INTRO / sizeof INTRO[0]))
#define N_ENDING ((int)(sizeof ENDING / sizeof ENDING[0]))
#undef K
#undef LU
