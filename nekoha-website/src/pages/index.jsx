const DISCORD_INVITE = 'https://discord.com/oauth2/authorize?client_id=1585849975647109276&permissions=1199431895338048&integration_type=0&scope=bot';
const FLUXER_INVITE = 'https://canary.fluxer.com/oauth2/authorize?client_id=1585834372995489792&scope=bot&permissions=22518410454092864';

function Index() {
    return (
        <>
            <div class="container">
                <div class="d-flex align-items-center gap-3 mb-4">
                    <img src="/pfp.jpg" class="rounded" width="128" height="128" alt="nekoha-bot" />
                    <div>
                        <h1 class="h2">nekoha-bot</h1>
                        <div>osu! bot for Discord and Fluxer.</div>
                    </div>
                </div>
                <div class="d-flex flex-column gap-5">
                    <div>
                        <p class="h5 card-title">Invite</p>
                        <div class="d-flex flex-wrap gap-2">
                            <a href={DISCORD_INVITE} class="btn btn-primary" target="_blank">Discord</a>
                            <a href={FLUXER_INVITE} class="btn btn-primary" target="_blank">Fluxer</a>
                        </div>
                    </div>
                    <div>
                        <p class="h5 card-title">Contact</p>
                        <div class="d-flex gap-2">
                            <span class="text-primary">Fluxer</span>
                            <span>railgun#8472</span>
                        </div>
                        <div class="d-flex gap-2">
                            <span class="text-primary">Discord</span>
                            <span>railgun_osu</span>
                        </div>
                        <div class="d-flex gap-2">
                            <span class="text-primary">osu!</span>
                            <span>Railgun_</span>
                        </div>
                    </div>
                </div>
            </div>
        </>
    );
}

export default Index