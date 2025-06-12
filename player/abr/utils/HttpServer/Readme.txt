This is a set of python scripts that provide HTTP servers for testing ABR Client playback.
The scripts use the Twisted python framework to provide customised web servers.

The "Live" scripts read a VOD playlist or manifest and dynamically generate a live playlist that references a portion of the VOD asset, a sliding window algorithm turns the VOD asset into a live channel, with a discontinuity at the end of the asset where it wraps around.

liveServer.py creates a live channel out of a VOD asset that is locally accessible (eg file access works, network shares can be used for source)
liveServerPlusEventHLS.py provides support for HLS Growing VOD content if you use the "hlsevent" 3rd argument.
liveServerPlusRedirect.py includes "/redirect/" path that allows client handling of redirect responses to be tested.
liveServerContentOnHex.py uses local playlist files (such as those in the "playlists" directory) to generate live channels but every segment request is redirected to the source VOD asset on http://hex.uk.nds.com

redirectToHex.py simply redirects all requests to the source VOD asset on http://hex.uk.nds.com

chunkedServer.py serves local VOD content but uses chunked HTTP transfers for all requests.

vodServerContentOnHex.py uses local playlist files (such as those in the "playlists" directory) but every segment request is redirected to the source VOD asset on http://hex.uk.nds.com

testServer.py is the main script and can provide vod or live content, run with '--help' to see the list of options.
All other server scripts have a hard-coded selection of options from testServer.py

testCompression.py serves a hardcoded playlist with HTTP compression enabled if the client requests it.
