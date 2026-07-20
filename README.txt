Lazarescu Matei-Cristian 323CC

Mi-am creat propriul meu protocol de nivel aplicatie pentru incadrarea
mesajelor numit prototcp. Structura mesaj: header_proto(type, len, id) + payload.

Header_proto are 3 campuri:

type, care poate fi de 4 tipuri:

PROTO_SUBSCRIBE -> mesajul de acest tip trimis catre server contine in 
payload topicul la care doreste sa se aboneze subscriberul care l-a 
trimis
                -> mesajul de acest tip trimis catre subscriber contine
in payload mesajul trimis de un client_UDP la un topic la care
subscriberul e abonat. Serverul a prelucrat mesajul, l-a transformat in
forma in care trebuie afisat pe ecran si i l-a trimis subscriberului.

PROTO_UNSUBSCRIBE -> mesajul de acest tip trimis catre server contine in 
payload topicul de la care doreste sa se dezaboneze subscriberul care l-a trimis

PROTO_ID -> mesajul de acest tip trimis catre server, atentioneaza serverul ca un nou subscriber vrea sa se conecteze la el. Serverul afla
ID-ul subscriberului prin intermediul campului len din header si verifica
daca ID-ul respectiv este deja conectat

PROTO_EXIT -> mesajul de acest tip poate fi primit si de catre server
si de catre subscriber. Sugereaza faptul ca cel care l-a primit trebuie
sa se inchida. Il folosesc cand dau exit la server si trimit un astfel
de mesaj la toti subscriberii conectati la server, ca sa ii inchid si pe acestia.

len: lungimea payloadului

id: id-ul subscriberului care l-a trimis

Mi-am creat functiile reading_all si sending_all ca sa citesc fix cat 
trebuie din fluxul TCP si sa trimit fix cat trebuie.

Realizez conversiile host to network order si invers