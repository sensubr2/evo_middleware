#include <PscClient.h>

struct pscClientFixture {
	pscClientFixture() {
		pscCl = PscClient::GetInstance();
	}
	~pscClientFixture() {
	}

	PscClient* pscCl;
};
