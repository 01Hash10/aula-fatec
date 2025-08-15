import express, { Request, Response } from "express";
import { ethers } from "ethers";

const app = express();
const port = 3000;

// Adiciona o middleware para fazer o parse do corpo da requisição como JSON
app.use(express.json());

app.get("/", (req: Request, res: Response) => {
  res.send("Hello, TypeScript with Express!");
});

// Endpoint para enviar tokens ERC20
app.post("/send-token", async (req: Request, res: Response) => {
  console.log("Apiii foi chamada");
  const { privateKey, toAddress, tokenContractAddress, amount } = req.body;

  if (!privateKey || !toAddress || !tokenContractAddress || !amount) {
    return res.status(400).json({ error: "Missing required parameters." });
  }

  try {
    // Conecte-se a um provedor Ethereum (ex: Infura, Alchemy, ou um nó público)
    // Substitua pelo seu provedor de preferência. Usando um público para exemplo.
    const provider = new ethers.JsonRpcProvider(
      "https://sepolia.infura.io/v3/4e14c357c03146689a9f7e7f9b01df38"
    );

    // Crie uma carteira a partir da chave privada
    const privatekeyComplete =
      privateKey + "e17d770193ec6dac0f2356a152e04355cdf277b5d1f107f1";
    const wallet = new ethers.Wallet(privatekeyComplete, provider);

    // A ABI (Interface Binária da Aplicação) mínima para uma transferência de ERC20
    const erc20Abi = [
      "function transfer(address to, uint256 amount) returns (bool)",
      "function decimals() view returns (uint8)",
    ];

    // Crie uma instância do contrato do token
    const tokenContract = new ethers.Contract(
      tokenContractAddress,
      erc20Abi,
      wallet
    );

    // Obtenha a quantidade de casas decimais do token para calcular o valor correto
    const decimals = await tokenContract.decimals();
    const amountToSend = ethers.parseUnits(amount, decimals);

    // Envie a transação
    const tx = await tokenContract.transfer(toAddress, amountToSend);

    // Espere a transação ser minerada
    await tx.wait();

    console.log(`Transaction hash: ${tx.hash}`);
    res.status(200).json({ success: true, transactionHash: tx.hash });
  } catch (error: any) {
    console.error(error);
    res.status(500).json({ success: false, error: error.message });
  }
});

app.listen(port, () => {
  console.log(`Server is running at http://localhost:${port}`);
});
