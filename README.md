**SAFA** : standing for Simple And Fast Archive.

**Main features** :

The mains features of the SAFA format are as follows : <br>
**Archiving** : Multiple files can be merged in a single container making sharing and storage easier. <br>
**Compression** : Each file can be compressed using zlib or left untouched. <br>
→ considering file formats such as jpg and png are already compressed, compressing them again is useless and sometimes makes them larger. <br>
**Individual access** : each file can be accessed without browsing the entire archive. <br>
**Clear organization** : The archive is divided in 3 parts : The archive header containing information about the archive in general, all files one after the other and the file info table containing the information about each file in the same order as files data. <br>
	→ This organization makes adding new elements much easier. <br>

The format is stored in little-endian or big-endian byte order depending on the computer architecture. <br>

Documentation link : https://docs.google.com/document/d/1FAACjxkwE2baNm8-J8ibQ6eOXE3hlahLA8bMjTF5Mek/edit?usp=sharing 
