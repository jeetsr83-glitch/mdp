from fastapi import FastAPI, HTTPException, status

try:
    from app.schemas.enterprise import MSMERegistration
except ImportError:
    from App.schemas.enterprise import MSMERegistration

app = FastAPI(
    title="MSME Digital Enablement Platform",
    description="Backend services for MSME verification, cataloging, and validation.",
    version="1.0.0"
)

# In-memory database simulation for prototype testing
msme_db ={} 

@app.post("/api/v1/enterprises", status_code=status.HTTP_201_CREATED)
async def register_msme(enterprise: MSMERegistration):
    # Core categorization logic according to standard Indian MSME definitions
    if enterprise.turnover_in_crores <= 5.0 and enterprise.investment_in_plant <= 1.0:
        enterprise.enterprise_type = "Micro"
    elif enterprise.turnover_in_crores <= 50.0 and enterprise.investment_in_plant <= 10.0:
        enterprise.enterprise_type = "Small"
    elif enterprise.turnover_in_crores <=250.0 and enterprise.investment_in_plant <=50.0:
        enterprise.enterprise_type = "Medium"
    else:
        raise HTTPException(
            status_code=status.HTTP_400_BAD_REQUEST,
            detail="Enterprise does not qualify as MSME based on turnover and investment."
        )
    msme_db[enterprise.udyam_number] = enterprise.model_dump()
    return {"message": "MSME registered successfully", "enterprise_type": enterprise.enterprise_type}
@app.get("/api/v1/enterprises/{udyam_number}", status_code=status.HTTP_200_OK)      
async def get_msme(udyam_number: str):
    if udyam_number not in msme_db:
        raise HTTPException(
            status_code=status.HTTP_404_NOT_FOUND,
            detail="MSME not found."
        )
    return msme_db[udyam_number]